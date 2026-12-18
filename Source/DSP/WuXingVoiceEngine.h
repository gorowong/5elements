#pragma once

#include "CantonesePhonemes.h"
#include "FormantBank.h"
#include "SimpleEcho.h"
#include "YinPitchTracker.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wuxing
{

enum class VoiceMode : int
{
    Talkbox = 0, // 喉管模式: raw guitar signal excited through Cantonese vocal tract (works on chords!)
    Miku    = 1  // 初音模式: Korg Miku style monophonic pitch-tracked bright Cantonese vocal synth
};

enum class WordOrderMode : int
{
    Selected = 0, // 1: Speak the word selected by the 五行 rotary knob
    Sequence = 1, // 2: Cycle 金 -> 木 -> 水 -> 火 -> 土 and repeat on each trigger
    Random   = 2  // 3: Pick a random element from 金木水火土 on each trigger
};

struct EngineParams
{
    float inputGainDb      = 0.0f;                   // -12 .. +24 dB
    float outputVolDb      = 0.0f;                   // -24 .. +12 dB
    Element element        = Element::Jin;           // 金 木 水 火 土 (rotary knob selection)
    VoiceMode mode         = VoiceMode::Talkbox;
    float speed            = 0.35f;                  // 0 = One-Shot, 0.03..1.0 = 1.15..7.5 Hz repeat on sustain
    float echo             = 0.25f;                  // 0..1 simple echo amount
    float dryWet           = 1.0f;                   // 0 = pure dry guitar, 1 = full 五行 effect
    bool bypassed          = false;
    bool autoMode          = false;                  // Auto-wah style input-attack trigger mode (no sustain loop)
    float sensitivity      = 0.55f;                  // 0..1 input attack trigger sensitivity
    WordOrderMode wordMode = WordOrderMode::Selected;// 0=Selected, 1=Sequence(金木水火土), 2=Random
};

struct TelemetrySnapshot
{
    float inputLevel     = 0.0f;
    float syllablePhase  = 0.0f;
    bool gateOpen        = false;
    float trackedPitchHz = 0.0f;
    int activeElement    = 0;
};

class WuXingVoiceEngine
{
public:
    void prepare(double sr)
    {
        sampleRate = std::max(8000.0, sr);
        vocalTract.prepare(sampleRate);
        pitchTracker.prepare(sampleRate);
        echoL.prepare(sampleRate);
        echoR.prepare(sampleRate);
        exciterHp.prepare(sampleRate);
        exciterHp.setParams(95.0f, 0.707f);
        mikuBrightLp.prepare(sampleRate);
        mikuBrightLp.setParams(6200.0f, 0.707f);

        // Envelope follower coefficients
        fastAtk = coeffFromMs(2.0f);
        fastRel = coeffFromMs(16.0f);
        slowAtk = coeffFromMs(24.0f);
        slowRel = coeffFromMs(95.0f);
        gateSmoothCoeff = coeffFromMs(10.0f);
        pitchGlideCoeff = coeffFromMs(18.0f);
        paramSmoothCoeff = coeffFromMs(12.0f);
        reset();
    }

    void reset()
    {
        vocalTract.reset();
        pitchTracker.reset();
        echoL.reset();
        echoR.reset();
        exciterHp.reset();
        mikuBrightLp.reset();

        envFast = 0.0f;
        envSlow = 0.0f;
        gateOpen = false;
        gateGain = 0.0f;
        syllablePhase = 0.0f;
        syllableActive = false;
        oneShotFinished = false;
        refractorySamples = 0;
        sustainSec = 0.0f;
        attackIntensity = 1.0f;

        glottalPhase = 0.0f;
        vibratoPhase = 0.0f;
        smoothedPitchHz = 261.63f;

        smInputGain = 1.0f;
        smOutputGain = 1.0f;
        smDryWet = 1.0f;
        smEcho = 0.25f;

        lastManualElement = Element::Jin;
        lastWordMode = WordOrderMode::Selected;
        activeElement = Element::Jin;
        seqCursor = -1;
        wordRng = 0x57584E47u; // "WXNG"
    }

    void processStereo(float* left, float* right, int numSamples, const EngineParams& p)
    {
        const float targetInGain  = dbToLinear(std::clamp(p.inputGainDb, -18.0f, 30.0f));
        const float targetOutGain = dbToLinear(std::clamp(p.outputVolDb, -36.0f, 18.0f));
        const float targetDryWet  = std::clamp(p.dryWet, 0.0f, 1.0f);
        const float targetEcho    = std::clamp(p.echo, 0.0f, 1.0f);
        const float speed         = std::clamp(p.speed, 0.0f, 1.0f);
        const float sens          = std::clamp(p.sensitivity, 0.0f, 1.0f);

        // Reset sequence cursor cleanly whenever user switches into Sequence mode
        if (p.wordMode != lastWordMode)
        {
            lastWordMode = p.wordMode;
            if (p.wordMode == WordOrderMode::Sequence)
                seqCursor = -1;
            else if (p.wordMode == WordOrderMode::Selected)
                activeElement = p.element;
        }

        // In Selected mode, turning the rotary knob mid-sustain immediately speaks the new element
        if (p.wordMode == WordOrderMode::Selected)
        {
            activeElement = p.element;
            if (p.element != lastManualElement)
            {
                lastManualElement = p.element;
                if (gateOpen)
                    triggerSyllable(p, false);
            }
        }
        else
        {
            lastManualElement = p.element;
        }

        // Sensitivity shapes attack trigger threshold, re-pick ratio, and lockout (auto-wah style!)
        // sens = 0.0 -> hard picks only (~ -27 dB); sens = 1.0 -> gentle fingerpicking (~ -52 dB)
        const float openThresh  = 0.045f * std::pow(0.0025f / 0.045f, sens);
        const float closeThresh = openThresh * 0.45f;
        const float rePickRatio = 2.45f - sens * 1.17f; // 2.45 down to 1.28
        const float rePickFloor = openThresh * 1.35f;
        const int lockoutSamples = static_cast<int>(sampleRate * (0.120f - sens * 0.068f)); // 120ms -> 52ms

        // Auto mode triggers strictly on input attack (like an auto-wah), never sustain-looping
        const bool isRepeatMode = (!p.autoMode) && (speed >= 0.03f);
        const float repeatHz = isRepeatMode
            ? (1.15f * std::pow(6.5f, (speed - 0.03f) / 0.97f)) // ~1.15 Hz up to ~7.5 Hz
            : 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            const float dryL = left[i];
            const float dryR = (right != nullptr) ? right[i] : dryL;

            smInputGain  += paramSmoothCoeff * (targetInGain  - smInputGain);
            smOutputGain += paramSmoothCoeff * (targetOutGain - smOutputGain);
            smDryWet     += paramSmoothCoeff * (targetDryWet  - smDryWet);
            smEcho       += paramSmoothCoeff * (targetEcho    - smEcho);

            if (p.bypassed)
                continue;

            const float monoIn = 0.5f * (dryL + dryR) * smInputGain;
            const float absIn = std::abs(monoIn);

            // 1. Dual envelope followers (fast for pick transient, slow for sustain)
            envFast += (absIn > envFast ? fastAtk : fastRel) * (absIn - envFast);
            envSlow += (absIn > envSlow ? slowAtk : slowRel) * (absIn - envSlow);

            // 2. Sensitivity-controlled hysteresis gate & pick-attack detector
            const bool wasOpen = gateOpen;
            if (!gateOpen && envFast > openThresh)
                gateOpen = true;
            else if (gateOpen && envSlow < closeThresh && envFast < closeThresh)
                gateOpen = false;

            if (refractorySamples > 0)
                --refractorySamples;

            const bool freshPick = gateOpen && !wasOpen;
            const bool rePick = gateOpen && (refractorySamples == 0)
                && (envFast > rePickFloor) && (envFast > envSlow * rePickRatio);

            if (freshPick || rePick)
            {
                // Capture auto-wah style dynamic pick strength
                const float normAttack = std::clamp(envFast / std::max(0.01f, openThresh * 6.0f), 0.35f, 1.25f);
                attackIntensity = p.autoMode ? normAttack : 1.0f;
                triggerSyllable(p, true);
                refractorySamples = lockoutSamples;
                sustainSec = 0.0f;
            }

            if (!gateOpen)
            {
                syllableActive = false;
                oneShotFinished = false;
                sustainSec = 0.0f;
            }
            else
            {
                sustainSec += static_cast<float>(1.0 / sampleRate);
            }

            const float targetGate = gateOpen ? 1.0f : 0.0f;
            gateGain += gateSmoothCoeff * (targetGate - gateGain);

            // 3. Advance Cantonese syllable phase for the active element
            const auto& spec = getSyllableSpec(activeElement);
            const float effectiveDuration = isRepeatMode
                ? std::min(spec.baseDurationSec, 0.96f / repeatHz)
                : spec.baseDurationSec;
            const float phaseInc = 1.0f / static_cast<float>(std::max(0.055f, effectiveDuration) * sampleRate);

            if (syllableActive && gateOpen)
            {
                if (!isRepeatMode)
                {
                    if (!oneShotFinished)
                    {
                        syllablePhase += phaseInc;
                        if (spec.isCheckedEnding)
                        {
                            if (syllablePhase >= 1.0f)
                            {
                                syllablePhase = 1.0f;
                                oneShotFinished = true;
                            }
                        }
                        else if (syllablePhase >= spec.holdPhase)
                        {
                            // Hold cleanly on resonant vowel tail until next attack
                            syllablePhase = spec.holdPhase;
                        }
                    }
                }
                else
                {
                    syllablePhase += phaseInc;
                    if (syllablePhase >= 1.0f)
                    {
                        syllablePhase -= 1.0f;
                        // In Sequence/Random mode, advance to the next Cantonese word on each repeat!
                        advanceActiveElement(p);
                    }
                }
            }

            const PhonemeFrame frame = sampleSyllableFrame(activeElement, syllablePhase);

            // 4. Feed pitch tracker continuously
            pitchTracker.pushSample(monoIn);

            // 5. Generate vocal carrier depending on Mode
            float voiceOut = 0.0f;
            const float dynamicEnv = std::clamp(std::sqrt(std::max(0.0f, envSlow * 2.2f)), 0.0f, 1.35f) * gateGain;
            // In Auto Mode, harder attacks open formants slightly brighter like an auto-wah!
            const float autoFormantBoost = p.autoMode ? (0.94f + 0.14f * std::clamp(attackIntensity, 0.35f, 1.25f)) : 1.0f;

            if (p.mode == VoiceMode::Talkbox)
            {
                const float cleaned = exciterHp.process(monoIn).hp;
                const float normDrive = cleaned / (envSlow + 0.045f);
                const float saturated = std::tanh(normDrive * 1.45f + 0.14f) - 0.138f;
                const float carrier = (0.68f * saturated + 0.32f * std::tanh(cleaned * 2.2f)) * dynamicEnv * 0.85f;

                const float consonantDrive = dynamicEnv * 0.58f * (p.autoMode ? (0.85f + 0.25f * attackIntensity) : 1.0f);
                voiceOut = vocalTract.process(carrier, frame, 1.0f * autoFormantBoost, consonantDrive) * 1.35f;
            }
            else
            {
                float targetHz = pitchTracker.getPitchHz();
                while (targetHz < 185.0f && targetHz > 40.0f)
                    targetHz *= 2.0f;
                while (targetHz > 950.0f)
                    targetHz *= 0.5f;

                smoothedPitchHz += pitchGlideCoeff * (targetHz - smoothedPitchHz);

                const float vibratoDepth = std::clamp((sustainSec - 0.12f) * 2.5f, 0.0f, 1.0f) * 0.14f;
                vibratoPhase += static_cast<float>(5.5 / sampleRate);
                if (vibratoPhase >= 1.0f) vibratoPhase -= 1.0f;
                const float vibSemi = std::sin(vibratoPhase * 6.2831853f) * vibratoDepth;

                const float freqHz = smoothedPitchHz * std::pow(2.0f, (frame.pitchSemi + vibSemi) / 12.0f);
                glottalPhase += static_cast<float>(freqHz / sampleRate);
                if (glottalPhase >= 1.0f) glottalPhase -= 1.0f;

                const float glottal = generateGlottalPulse(glottalPhase);
                const float breath = nextBreathNoise() * 0.045f;
                const float mikuCarrier = mikuBrightLp.process(glottal + breath).lp * dynamicEnv * 0.92f;

                const float consonantDrive = dynamicEnv * 0.64f * (p.autoMode ? (0.85f + 0.25f * attackIntensity) : 1.0f);
                voiceOut = vocalTract.process(mikuCarrier, frame, 1.16f * autoFormantBoost, consonantDrive) * 1.42f;
            }

            voiceOut = std::tanh(voiceOut * 0.92f);

            // 6. Simple warm stompbox echo
            const float wetL = echoL.process(voiceOut, smEcho);
            const float wetR = echoR.process(voiceOut, smEcho);

            // 7. Dry/Wet blend + Output Volume + soft safety ceiling
            const float mix = smDryWet;
            const float outL = std::tanh(((dryL * (1.0f - mix)) + (wetL * mix)) * smOutputGain * 0.92f);
            const float outR = std::tanh(((dryR * (1.0f - mix)) + (wetR * mix)) * smOutputGain * 0.92f);

            left[i] = outL;
            if (right != nullptr)
                right[i] = outR;
        }

        // Update GUI telemetry snapshot
        telemetry.inputLevel     = std::clamp(envFast * 2.5f, 0.0f, 1.0f);
        telemetry.syllablePhase  = syllablePhase;
        telemetry.gateOpen       = gateOpen;
        telemetry.trackedPitchHz = smoothedPitchHz;
        telemetry.activeElement  = static_cast<int>(activeElement);
    }

    TelemetrySnapshot getTelemetry() const { return telemetry; }

private:
    void advanceActiveElement(const EngineParams& p)
    {
        if (p.wordMode == WordOrderMode::Selected)
        {
            activeElement = p.element;
        }
        else if (p.wordMode == WordOrderMode::Sequence)
        {
            // Strict 金(0) -> 木(1) -> 水(2) -> 火(3) -> 土(4) -> 金(0) repeat!
            seqCursor = (seqCursor + 1) % 5;
            activeElement = static_cast<Element>(seqCursor);
        }
        else // WordOrderMode::Random
        {
            // Pick a fresh random element (avoids repeating the exact same word twice in a row)
            wordRng ^= wordRng << 13;
            wordRng ^= wordRng >> 17;
            wordRng ^= wordRng << 5;
            const int prev = static_cast<int>(activeElement);
            const int pick = static_cast<int>(wordRng % 4u);
            const int nextIdx = (pick >= prev) ? (pick + 1) : pick;
            activeElement = static_cast<Element>(nextIdx);
        }
    }

    void triggerSyllable(const EngineParams& p, bool advanceWord)
    {
        if (advanceWord)
            advanceActiveElement(p);
        syllablePhase = 0.0f;
        syllableActive = true;
        oneShotFinished = false;
    }

    float coeffFromMs(float ms) const
    {
        const float sec = std::max(0.0002f, ms * 0.001f);
        return 1.0f - std::exp(-1.0f / static_cast<float>(sec * sampleRate));
    }

    static float dbToLinear(float db)
    {
        return std::pow(10.0f, db * 0.05f);
    }

    static float generateGlottalPulse(float phase)
    {
        constexpr float tp = 0.42f;
        constexpr float tn = 0.58f;
        float g = 0.0f;
        if (phase < tp)
            g = 0.5f * (1.0f - std::cos(3.14159265f * phase / tp));
        else if (phase < tn)
            g = std::cos(1.57079632f * (phase - tp) / (tn - tp));
        const float saw = 1.0f - 2.0f * phase;
        return (g - 0.30f) * 1.15f + saw * 0.34f;
    }

    float nextBreathNoise()
    {
        breathRng ^= breathRng << 13;
        breathRng ^= breathRng >> 17;
        breathRng ^= breathRng << 5;
        return (static_cast<float>(breathRng) * 4.656612875e-10f) - 1.0f;
    }

    double sampleRate = 48000.0;
    FormantVocalTract vocalTract;
    YinPitchTracker pitchTracker;
    SimpleEcho echoL, echoR;
    TptSvf exciterHp;
    TptSvf mikuBrightLp;

    float fastAtk = 0.01f, fastRel = 0.001f;
    float slowAtk = 0.001f, slowRel = 0.0002f;
    float gateSmoothCoeff = 0.005f;
    float pitchGlideCoeff = 0.002f;
    float paramSmoothCoeff = 0.004f;

    float envFast = 0.0f;
    float envSlow = 0.0f;
    bool gateOpen = false;
    float gateGain = 0.0f;

    float syllablePhase = 0.0f;
    bool syllableActive = false;
    bool oneShotFinished = false;
    int refractorySamples = 0;
    float sustainSec = 0.0f;
    float attackIntensity = 1.0f;

    float glottalPhase = 0.0f;
    float vibratoPhase = 0.0f;
    float smoothedPitchHz = 261.63f;

    float smInputGain = 1.0f;
    float smOutputGain = 1.0f;
    float smDryWet = 1.0f;
    float smEcho = 0.25f;

    Element lastManualElement = Element::Jin;
    WordOrderMode lastWordMode = WordOrderMode::Selected;
    Element activeElement = Element::Jin;
    int seqCursor = -1;
    std::uint32_t wordRng = 0x57584E47u;
    std::uint32_t breathRng = 0x4D494B55u;

    TelemetrySnapshot telemetry;
};

} // namespace wuxing
