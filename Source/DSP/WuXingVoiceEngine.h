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

struct EngineParams
{
    float inputGainDb  = 0.0f;            // -12 .. +24 dB
    float outputVolDb  = 0.0f;            // -24 .. +12 dB
    Element element    = Element::Jin;    // 金 木 水 火 土
    VoiceMode mode     = VoiceMode::Talkbox;
    float speed        = 0.35f;           // 0 = One-Shot, 0.03..1.0 = 1.2..7.5 Hz repeat on sustain
    float echo         = 0.25f;           // 0..1 simple echo amount
    float dryWet       = 1.0f;            // 0 = pure dry guitar, 1 = full 五行 effect
    bool bypassed      = false;
};

struct TelemetrySnapshot
{
    float inputLevel    = 0.0f;
    float syllablePhase = 0.0f;
    bool gateOpen       = false;
    float trackedPitchHz = 0.0f;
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
        fastAtk = coeffFromMs(2.5f);
        fastRel = coeffFromMs(18.0f);
        slowAtk = coeffFromMs(22.0f);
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

        glottalPhase = 0.0f;
        vibratoPhase = 0.0f;
        smoothedPitchHz = 261.63f;

        smInputGain = 1.0f;
        smOutputGain = 1.0f;
        smDryWet = 1.0f;
        smEcho = 0.25f;
        lastElement = Element::Jin;
    }

    void processStereo(float* left, float* right, int numSamples, const EngineParams& p)
    {
        const float targetInGain  = dbToLinear(std::clamp(p.inputGainDb, -18.0f, 30.0f));
        const float targetOutGain = dbToLinear(std::clamp(p.outputVolDb, -36.0f, 18.0f));
        const float targetDryWet  = std::clamp(p.dryWet, 0.0f, 1.0f);
        const float targetEcho    = std::clamp(p.echo, 0.0f, 1.0f);
        const float speed         = std::clamp(p.speed, 0.0f, 1.0f);

        // Switching elements mid-sustain immediately re-articulates the new Cantonese word!
        if (p.element != lastElement)
        {
            lastElement = p.element;
            if (gateOpen)
                triggerSyllable();
        }

        const auto& spec = getSyllableSpec(p.element);
        const bool isRepeatMode = (speed >= 0.03f);
        const float repeatHz = isRepeatMode
            ? (1.15f * std::pow(6.5f, (speed - 0.03f) / 0.97f)) // ~1.15 Hz up to ~7.5 Hz
            : 0.0f;
        const float effectiveDuration = isRepeatMode
            ? std::min(spec.baseDurationSec, 0.96f / repeatHz)
            : spec.baseDurationSec;
        const float phaseInc = 1.0f / static_cast<float>(std::max(0.055f, effectiveDuration) * sampleRate);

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

            // 2. Hysteresis gate & pick-attack onset detection
            constexpr float kOpenThresh  = 0.0075f; // ~ -42.5 dB
            constexpr float kCloseThresh = 0.0032f; // ~ -50 dB

            const bool wasOpen = gateOpen;
            if (!gateOpen && envFast > kOpenThresh)
                gateOpen = true;
            else if (gateOpen && envSlow < kCloseThresh && envFast < kCloseThresh)
                gateOpen = false;

            if (refractorySamples > 0)
                --refractorySamples;

            const bool freshPick = gateOpen && !wasOpen;
            const bool rePick = gateOpen && (refractorySamples == 0)
                && (envFast > 0.018f) && (envFast > envSlow * 1.85f);

            if (freshPick || rePick)
            {
                triggerSyllable();
                refractorySamples = static_cast<int>(sampleRate * 0.085); // 85ms refractory window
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

            // 3. Advance Cantonese syllable phase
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
                            // Smoothly park on the resonant vowel during sustained one-shot note
                            syllablePhase = spec.holdPhase;
                        }
                    }
                }
                else
                {
                    syllablePhase += phaseInc;
                    if (syllablePhase >= 1.0f)
                    {
                        // Repeat! Re-trigger Cantonese syllable rhythmically at Speed knob rate
                        syllablePhase -= 1.0f;
                    }
                }
            }

            const PhonemeFrame frame = sampleSyllableFrame(p.element, syllablePhase);

            // 4. Feed pitch tracker continuously (so Miku locks instantly on note-on)
            pitchTracker.pushSample(monoIn);

            // 5. Generate vocal carrier depending on Mode
            float voiceOut = 0.0f;
            const float dynamicEnv = std::clamp(std::sqrt(std::max(0.0f, envSlow * 2.2f)), 0.0f, 1.35f) * gateGain;

            if (p.mode == VoiceMode::Talkbox)
            {
                // Talkbox harmonic pre-exciter: enriches clean guitar with vocal-band harmonics
                const float cleaned = exciterHp.process(monoIn).hp;
                const float normDrive = cleaned / (envSlow + 0.045f);
                const float saturated = std::tanh(normDrive * 1.45f + 0.14f) - 0.138f;
                const float carrier = (0.68f * saturated + 0.32f * std::tanh(cleaned * 2.2f)) * dynamicEnv * 0.85f;

                const float consonantDrive = dynamicEnv * 0.58f;
                voiceOut = vocalTract.process(carrier, frame, 1.0f, consonantDrive) * 1.35f;
            }
            else
            {
                // Korg Miku Mode: pitch-tracked bright Cantonese singing synth!
                float targetHz = pitchTracker.getPitchHz();
                // Map low guitar strings into bright Miku singing register (~185 - 920 Hz)
                while (targetHz < 185.0f && targetHz > 40.0f)
                    targetHz *= 2.0f;
                while (targetHz > 950.0f)
                    targetHz *= 0.5f;

                smoothedPitchHz += pitchGlideCoeff * (targetHz - smoothedPitchHz);

                // Subtle Cantonese tone micro-inflection + natural blooming vibrato
                const float vibratoDepth = std::clamp((sustainSec - 0.12f) * 2.5f, 0.0f, 1.0f) * 0.14f; // +/-14 cents
                vibratoPhase += static_cast<float>(5.5 / sampleRate);
                if (vibratoPhase >= 1.0f) vibratoPhase -= 1.0f;
                const float vibSemi = std::sin(vibratoPhase * 6.2831853f) * vibratoDepth;

                const float freqHz = smoothedPitchHz * std::pow(2.0f, (frame.pitchSemi + vibSemi) / 12.0f);
                glottalPhase += static_cast<float>(freqHz / sampleRate);
                if (glottalPhase >= 1.0f) glottalPhase -= 1.0f;

                // Rosenberg-inspired glottal pulse (rich vocal harmonic slope + slight breathiness)
                const float glottal = generateGlottalPulse(glottalPhase);
                const float breath = nextBreathNoise() * 0.045f;
                const float mikuCarrier = mikuBrightLp.process(glottal + breath).lp * dynamicEnv * 0.92f;

                const float consonantDrive = dynamicEnv * 0.64f;
                // 1.16x formant shift gives that bright, unmistakable Miku vocal character!
                voiceOut = vocalTract.process(mikuCarrier, frame, 1.16f, consonantDrive) * 1.42f;
            }

            // Soft vocal bus polish
            voiceOut = std::tanh(voiceOut * 0.92f);

            // 6. Simple warm stompbox echo (post-vocal so tails linger gracefully!)
            const float wetL = echoL.process(voiceOut, smEcho);
            const float wetR = echoR.process(voiceOut, smEcho);

            // 7. Dry/Wet blend + Output Volume + transparent safety ceiling
            const float mix = smDryWet;
            const float outL = std::tanh(((dryL * (1.0f - mix)) + (wetL * mix)) * smOutputGain * 0.92f);
            const float outR = std::tanh(((dryR * (1.0f - mix)) + (wetR * mix)) * smOutputGain * 0.92f);

            left[i] = outL;
            if (right != nullptr)
                right[i] = outR;
        }

        // Update GUI telemetry snapshot
        telemetry.inputLevel = std::clamp(envFast * 2.5f, 0.0f, 1.0f);
        telemetry.syllablePhase = syllablePhase;
        telemetry.gateOpen = gateOpen;
        telemetry.trackedPitchHz = smoothedPitchHz;
    }

    TelemetrySnapshot getTelemetry() const { return telemetry; }

private:
    void triggerSyllable()
    {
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
        // Rosenberg glottal pulse: smooth rise (0..0.42), brisk closing slope (0.42..0.58), closed glottis (0.58..1.0)
        constexpr float tp = 0.42f;
        constexpr float tn = 0.58f;
        float g = 0.0f;
        if (phase < tp)
        {
            g = 0.5f * (1.0f - std::cos(3.14159265f * phase / tp));
        }
        else if (phase < tn)
        {
            g = std::cos(1.57079632f * (phase - tp) / (tn - tp));
        }
        // Derivative-like high-frequency emphasis via sawtooth blend for crisp upper formants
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

    float glottalPhase = 0.0f;
    float vibratoPhase = 0.0f;
    float smoothedPitchHz = 261.63f;

    float smInputGain = 1.0f;
    float smOutputGain = 1.0f;
    float smDryWet = 1.0f;
    float smEcho = 0.25f;
    Element lastElement = Element::Jin;
    std::uint32_t breathRng = 0x4D494B55u;

    TelemetrySnapshot telemetry;
};

} // namespace wuxing
