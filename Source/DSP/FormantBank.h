#pragma once

#include "CantonesePhonemes.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wuxing
{

// Cytomic / TPT trapezoidal state-variable filter (unconditionally stable under fast modulation)
class TptSvf
{
public:
    void prepare(double sr)
    {
        sampleRate = std::max(8000.0, sr);
        reset();
    }

    void reset()
    {
        ic1eq = 0.0f;
        ic2eq = 0.0f;
    }

    void setParams(float freqHz, float q)
    {
        const float maxFreq = static_cast<float>(sampleRate * 0.45);
        const float fc = std::clamp(freqHz, 30.0f, maxFreq);
        const float clampedQ = std::clamp(q, 0.4f, 24.0f);
        g = std::tan(3.14159265358979323846f * fc / static_cast<float>(sampleRate));
        k = 1.0f / clampedQ;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    struct Outputs
    {
        float lp;
        float bp;
        float hp;
        float notch;
    };

    inline Outputs process(float v0)
    {
        const float v3 = v0 - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        // Flush tiny denormals
        if (std::abs(ic1eq) < 1.0e-20f) ic1eq = 0.0f;
        if (std::abs(ic2eq) < 1.0e-20f) ic2eq = 0.0f;

        const float hp = v0 - k * v1 - v2;
        const float notch = v0 - k * v1;
        return { v2, v1, hp, notch };
    }

private:
    double sampleRate = 48000.0;
    float g = 0.1f, k = 1.0f;
    float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    float ic1eq = 0.0f, ic2eq = 0.0f;
};

// 4-formant vocal tract filter bank + nasal anti-formant + dual-band consonant noise generator
class FormantVocalTract
{
public:
    void prepare(double sr)
    {
        sampleRate = std::max(8000.0, sr);
        for (auto& f : formants)
            f.prepare(sampleRate);
        nasalNotch.prepare(sampleRate);
        nasalLp.prepare(sampleRate);
        noiseBand1.prepare(sampleRate);
        noiseBand2.prepare(sampleRate);
        noiseHp.prepare(sampleRate);
        reset();
    }

    void reset()
    {
        for (auto& f : formants)
            f.reset();
        nasalNotch.reset();
        nasalLp.reset();
        noiseBand1.reset();
        noiseBand2.reset();
        noiseHp.reset();
    }

    // formantScale = 1.0 for Talkbox natural vocal tract, ~1.16 for bright Miku singing voice
    float process(float voicedCarrier, const PhonemeFrame& frame, float formantScale, float consonantDrive)
    {
        const float fScale = std::clamp(formantScale, 0.75f, 1.35f);
        formants[0].setParams(frame.f1 * fScale, frame.q1);
        formants[1].setParams(frame.f2 * fScale, frame.q2);
        formants[2].setParams(frame.f3 * fScale, frame.q3);
        formants[3].setParams(frame.f4 * fScale, frame.q4);

        // Bandpass outputs are normalized with Q compensation so formant peaks stay punchy and balanced
        const float b1 = formants[0].process(voicedCarrier).bp * frame.g1 * 2.15f;
        const float b2 = formants[1].process(voicedCarrier).bp * frame.g2 * 2.45f;
        const float b3 = formants[2].process(voicedCarrier).bp * frame.g3 * 1.90f;
        const float b4 = formants[3].process(voicedCarrier).bp * frame.g4 * 1.35f;

        // Alternate polarities slightly reduce phase cancellation between adjacent formants
        float vocal = (b1 - b2 + b3 - b4) * frame.voicedGain;

        // Bilabial nasal (/m/) shaping: anti-formant zero around 1350 Hz + warm lowpass damping
        if (frame.nasalAmount > 0.001f)
        {
            nasalNotch.setParams(1350.0f * fScale, 2.2f);
            nasalLp.setParams(720.0f * fScale, 0.85f);
            const float notched = nasalNotch.process(vocal).notch;
            const float muffled = nasalLp.process(notched).lp * 1.35f;
            vocal = vocal * (1.0f - frame.nasalAmount) + muffled * frame.nasalAmount;
        }

        // Consonant noise bursts (/k/, /s/, /f/, /tʰ/)
        float consonant = 0.0f;
        if (frame.noiseGain > 0.001f && consonantDrive > 0.0005f)
        {
            const float white = nextNoise();
            noiseHp.setParams(650.0f, 0.707f);
            const float brightNoise = noiseHp.process(white).hp;

            noiseBand1.setParams(frame.noiseCenterHz, frame.noiseQ);
            float n = noiseBand1.process(brightNoise).bp * 1.55f;

            if (frame.noiseHiHz > 100.0f)
            {
                noiseBand2.setParams(frame.noiseHiHz, std::max(1.2f, frame.noiseQ * 0.85f));
                n += noiseBand2.process(brightNoise).bp * 1.15f;
            }
            consonant = n * frame.noiseGain * consonantDrive;
        }

        return vocal + consonant;
    }

private:
    inline float nextNoise()
    {
        // Fast deterministic xorshift32 PRNG in [-1, 1]
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        return (static_cast<float>(rngState) * 4.656612875e-10f) - 1.0f;
    }

    double sampleRate = 48000.0;
    TptSvf formants[4];
    TptSvf nasalNotch;
    TptSvf nasalLp;
    TptSvf noiseBand1;
    TptSvf noiseBand2;
    TptSvf noiseHp;
    std::uint32_t rngState = 0x57555849u; // "WUXI"
};

} // namespace wuxing
