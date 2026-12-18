#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace wuxing
{

enum class Element : int
{
    Jin = 0,  // 金 gam1 (/kɐm˥/)
    Mu  = 1,  // 木 muk6 (/mʊk̚˨/)
    Shui = 2, // 水 seoi2 (/sɵy˧˥/)
    Huo = 3,  // 火 fo2 (/fɔː˧˥/)
    Tu  = 4   // 土 tou2 (/tʰou˧˥/)
};

struct PhonemeFrame
{
    float t;             // Normalized time [0.0, 1.0]
    float f1, f2, f3, f4; // Formant frequencies (Hz)
    float q1, q2, q3, q4; // Formant Q factors
    float g1, g2, g3, g4; // Formant linear gains
    float voicedGain;    // [0..1] vocal tract voiced carrier level
    float noiseGain;     // [0..1] consonant burst / fricative / aspiration level
    float noiseCenterHz; // Primary consonant noise center frequency (Hz)
    float noiseHiHz;     // Secondary high-band consonant frequency (Hz, 0 = unused)
    float noiseQ;        // Consonant noise filter Q
    float nasalAmount;   // [0..1] bilabial /m/ nasal damping & anti-formant depth
    float pitchSemi;     // Subtle Cantonese tone micro-inflection (semitones, Miku mode)
};

struct SyllableSpec
{
    const char* kanji;
    const char* jyutping;
    float baseDurationSec;
    bool isCheckedEnding; // True for 入聲 (木 muk6) - abrupt unreleased stop
    float holdPhase;      // Normalized phase where sustained one-shot vowel rests
    const PhonemeFrame* frames;
    std::size_t numFrames;
};

namespace detail
{

// 金 (gam1): /k/ unaspirated velar burst -> /ɐ/ open central -> /m/ bilabial nasal closure
inline constexpr PhonemeFrame kJinFrames[] = {
    //  t     f1     f2      f3      f4     q1   q2   q3    q4    g1    g2    g3    g4   voic  nois  nCtr   nHi    nQ   nasal pSemi
    { 0.00f, 440.f, 1780.f, 2550.f, 3500.f, 5.f, 7.f, 9.f, 11.f, 0.4f, 0.6f, 0.3f, 0.2f, 0.04f, 0.78f, 2150.f, 3800.f, 2.2f, 0.00f,  0.25f },
    { 0.06f, 640.f, 1460.f, 2550.f, 3500.f, 6.f, 8.f, 10.f, 12.f, 1.0f, 0.85f, 0.42f, 0.22f, 0.85f, 0.14f, 2000.f, 0.f,    1.8f, 0.00f,  0.10f },
    { 0.16f, 720.f, 1380.f, 2550.f, 3500.f, 6.f, 8.f, 10.f, 12.f, 1.0f, 0.90f, 0.45f, 0.25f, 1.00f, 0.00f, 1800.f, 0.f,    1.5f, 0.00f,  0.00f },
    { 0.44f, 690.f, 1320.f, 2500.f, 3450.f, 6.f, 8.f, 10.f, 12.f, 1.0f, 0.86f, 0.42f, 0.22f, 1.00f, 0.00f, 1800.f, 0.f,    1.5f, 0.05f,  0.00f },
    { 0.58f, 360.f, 1060.f, 2260.f, 3200.f, 7.f, 9.f, 10.f, 11.f, 0.95f, 0.42f, 0.20f, 0.10f, 0.82f, 0.00f, 1200.f, 0.f,    1.5f, 0.72f, -0.05f },
    { 0.84f, 265.f,  980.f, 2200.f, 3150.f, 7.f, 9.f, 10.f, 11.f, 0.95f, 0.32f, 0.15f, 0.08f, 0.72f, 0.00f, 1200.f, 0.f,    1.5f, 0.90f, -0.05f },
    { 1.00f, 260.f,  960.f, 2200.f, 3100.f, 7.f, 9.f, 10.f, 11.f, 0.85f, 0.28f, 0.12f, 0.06f, 0.35f, 0.00f, 1200.f, 0.f,    1.5f, 0.92f, -0.05f }
};

// 木 (muk6): /m/ bilabial nasal -> /ʊ/ rounded back vowel -> /k̚/ abrupt unreleased velar stop (入聲)
inline constexpr PhonemeFrame kMuFrames[] = {
    { 0.00f, 265.f,  960.f, 2200.f, 3150.f, 7.f, 9.f, 10.f, 11.f, 0.90f, 0.30f, 0.15f, 0.08f, 0.58f, 0.00f, 1100.f, 0.f,    1.5f, 0.88f, -0.15f },
    { 0.20f, 285.f,  950.f, 2240.f, 3200.f, 7.f, 9.f, 10.f, 11.f, 0.95f, 0.38f, 0.18f, 0.10f, 0.72f, 0.00f, 1100.f, 0.f,    1.5f, 0.78f, -0.10f },
    { 0.28f, 415.f,  850.f, 2380.f, 3300.f, 6.f, 8.f, 10.f, 12.f, 1.00f, 0.78f, 0.32f, 0.16f, 1.00f, 0.00f, 1200.f, 0.f,    1.5f, 0.00f,  0.00f },
    { 0.66f, 405.f,  840.f, 2380.f, 3300.f, 6.f, 8.f, 10.f, 12.f, 1.00f, 0.76f, 0.30f, 0.15f, 0.98f, 0.00f, 1200.f, 0.f,    1.5f, 0.00f, -0.05f },
    { 0.76f, 340.f, 1080.f, 2350.f, 3250.f, 6.f, 8.f, 10.f, 12.f, 0.70f, 0.50f, 0.22f, 0.10f, 0.22f, 0.22f, 1350.f, 0.f,    2.4f, 0.25f, -0.25f },
    { 0.83f, 300.f, 1120.f, 2300.f, 3200.f, 6.f, 8.f, 10.f, 12.f, 0.35f, 0.25f, 0.12f, 0.05f, 0.02f, 0.03f, 1350.f, 0.f,    2.0f, 0.40f, -0.30f },
    { 1.00f, 300.f, 1120.f, 2300.f, 3200.f, 6.f, 8.f, 10.f, 12.f, 0.20f, 0.15f, 0.08f, 0.04f, 0.00f, 0.00f, 1350.f, 0.f,    2.0f, 0.40f, -0.30f }
};

// 水 (seoi2): /s/ crisp sibilant -> /ɵ/ mid-central rounded -> /y/ front rounded diphthong (Tone 2 rise)
inline constexpr PhonemeFrame kShuiFrames[] = {
    { 0.00f, 440.f, 1520.f, 2380.f, 3400.f, 6.f, 8.f, 10.f, 12.f, 0.30f, 0.40f, 0.30f, 0.20f, 0.02f, 0.96f, 5600.f, 7800.f, 2.8f, 0.00f, -0.15f },
    { 0.24f, 460.f, 1460.f, 2350.f, 3380.f, 6.f, 8.f, 10.f, 12.f, 0.55f, 0.60f, 0.35f, 0.20f, 0.12f, 0.88f, 5400.f, 7500.f, 2.6f, 0.00f, -0.10f },
    { 0.32f, 470.f, 1400.f, 2320.f, 3350.f, 6.f, 8.f, 10.f, 12.f, 1.00f, 0.92f, 0.45f, 0.22f, 1.00f, 0.06f, 5000.f, 7000.f, 2.2f, 0.00f,  0.00f },
    { 0.54f, 435.f, 1520.f, 2330.f, 3380.f, 6.f, 8.f, 10.f, 12.f, 1.00f, 0.95f, 0.46f, 0.24f, 1.00f, 0.00f, 4800.f, 0.f,    2.0f, 0.00f,  0.10f },
    { 0.76f, 310.f, 1940.f, 2370.f, 3450.f, 6.f, 9.f, 10.f, 12.f, 0.96f, 0.96f, 0.48f, 0.25f, 0.96f, 0.00f, 4800.f, 0.f,    2.0f, 0.00f,  0.35f },
    { 0.92f, 290.f, 2020.f, 2380.f, 3480.f, 6.f, 9.f, 10.f, 12.f, 0.90f, 0.90f, 0.44f, 0.22f, 0.84f, 0.00f, 4800.f, 0.f,    2.0f, 0.00f,  0.45f },
    { 1.00f, 290.f, 2000.f, 2380.f, 3480.f, 6.f, 9.f, 10.f, 12.f, 0.80f, 0.80f, 0.38f, 0.18f, 0.52f, 0.00f, 4800.f, 0.f,    2.0f, 0.00f,  0.45f }
};

// 火 (fo2): /f/ labiodental fricative -> /ɔː/ open-mid back rounded vowel (Tone 2 gentle rise)
inline constexpr PhonemeFrame kHuoFrames[] = {
    { 0.00f, 520.f,  940.f, 2450.f, 3400.f, 6.f, 8.f, 10.f, 12.f, 0.35f, 0.40f, 0.25f, 0.15f, 0.03f, 0.86f, 2150.f, 4900.f, 1.2f, 0.00f, -0.15f },
    { 0.22f, 560.f,  920.f, 2450.f, 3400.f, 6.f, 8.f, 10.f, 12.f, 0.60f, 0.55f, 0.30f, 0.16f, 0.14f, 0.74f, 2050.f, 4600.f, 1.2f, 0.00f, -0.08f },
    { 0.31f, 590.f,  910.f, 2460.f, 3420.f, 6.f, 8.f, 10.f, 12.f, 1.00f, 0.88f, 0.38f, 0.20f, 1.00f, 0.05f, 1900.f, 4200.f, 1.1f, 0.00f,  0.00f },
    { 0.66f, 575.f,  890.f, 2440.f, 3380.f, 6.f, 8.f, 10.f, 12.f, 1.00f, 0.86f, 0.36f, 0.18f, 0.98f, 0.00f, 1800.f, 0.f,    1.1f, 0.00f,  0.18f },
    { 0.88f, 535.f,  850.f, 2410.f, 3350.f, 6.f, 8.f, 10.f, 12.f, 0.95f, 0.82f, 0.32f, 0.16f, 0.88f, 0.00f, 1800.f, 0.f,    1.1f, 0.00f,  0.40f },
    { 1.00f, 520.f,  835.f, 2400.f, 3320.f, 6.f, 8.f, 10.f, 12.f, 0.85f, 0.72f, 0.28f, 0.14f, 0.52f, 0.00f, 1800.f, 0.f,    1.1f, 0.00f,  0.40f }
};

// 土 (tou2): /tʰ/ strongly aspirated alveolar plosive -> /o/ -> /u/ back rounded diphthong
inline constexpr PhonemeFrame kTuFrames[] = {
    { 0.00f, 420.f, 1550.f, 2500.f, 3450.f, 6.f, 8.f, 10.f, 12.f, 0.25f, 0.35f, 0.25f, 0.15f, 0.00f, 1.00f, 3750.f, 6400.f, 2.0f, 0.00f, -0.10f },
    { 0.06f, 470.f, 1080.f, 2420.f, 3380.f, 6.f, 8.f, 10.f, 12.f, 0.35f, 0.40f, 0.25f, 0.15f, 0.06f, 0.84f, 1800.f, 3600.f, 1.1f, 0.00f, -0.05f },
    { 0.21f, 480.f,  910.f, 2390.f, 3350.f, 6.f, 8.f, 10.f, 12.f, 0.55f, 0.55f, 0.30f, 0.16f, 0.20f, 0.62f, 1650.f, 3200.f, 1.1f, 0.00f,  0.00f },
    { 0.27f, 485.f,  885.f, 2380.f, 3350.f, 6.f, 8.f, 10.f, 12.f, 1.00f, 0.85f, 0.36f, 0.18f, 1.00f, 0.04f, 1600.f, 0.f,    1.1f, 0.00f,  0.00f },
    { 0.54f, 445.f,  835.f, 2360.f, 3330.f, 6.f, 8.f, 10.f, 12.f, 1.00f, 0.82f, 0.34f, 0.17f, 0.98f, 0.00f, 1600.f, 0.f,    1.1f, 0.00f,  0.14f },
    { 0.80f, 325.f,  695.f, 2310.f, 3280.f, 6.f, 9.f, 10.f, 12.f, 0.95f, 0.74f, 0.30f, 0.15f, 0.90f, 0.00f, 1600.f, 0.f,    1.1f, 0.00f,  0.38f },
    { 1.00f, 310.f,  670.f, 2300.f, 3260.f, 6.f, 9.f, 10.f, 12.f, 0.82f, 0.65f, 0.25f, 0.12f, 0.52f, 0.00f, 1600.f, 0.f,    1.1f, 0.00f,  0.40f }
};

inline constexpr std::array<SyllableSpec, 5> kSyllables = {{
    { "金", "gam1",  0.245f, false, 0.72f, kJinFrames,  std::size(kJinFrames)  },
    { "木", "muk6",  0.195f, true,  0.86f, kMuFrames,   std::size(kMuFrames)   },
    { "水", "seoi2", 0.285f, false, 0.82f, kShuiFrames, std::size(kShuiFrames) },
    { "火", "fo2",   0.270f, false, 0.74f, kHuoFrames,  std::size(kHuoFrames)  },
    { "土", "tou2",  0.280f, false, 0.78f, kTuFrames,   std::size(kTuFrames)   }
}};

} // namespace detail

inline const SyllableSpec& getSyllableSpec(Element el)
{
    const auto idx = static_cast<std::size_t>(std::clamp(static_cast<int>(el), 0, 4));
    return detail::kSyllables[idx];
}

inline PhonemeFrame sampleSyllableFrame(Element el, float normalizedPhase)
{
    const auto& spec = getSyllableSpec(el);
    const float t = std::clamp(normalizedPhase, 0.0f, 1.0f);

    if (t <= spec.frames[0].t)
        return spec.frames[0];
    if (t >= spec.frames[spec.numFrames - 1].t)
        return spec.frames[spec.numFrames - 1];

    for (std::size_t i = 0; i + 1 < spec.numFrames; ++i)
    {
        const auto& a = spec.frames[i];
        const auto& b = spec.frames[i + 1];
        if (t >= a.t && t <= b.t)
        {
            const float span = std::max(1.0e-5f, b.t - a.t);
            const float u = (t - a.t) / span;
            // Smoothstep for natural vocal tract coarticulation
            const float s = u * u * (3.0f - 2.0f * u);
            auto lerp = [s](float x, float y) { return x + (y - x) * s; };

            return PhonemeFrame {
                t,
                lerp(a.f1, b.f1), lerp(a.f2, b.f2), lerp(a.f3, b.f3), lerp(a.f4, b.f4),
                lerp(a.q1, b.q1), lerp(a.q2, b.q2), lerp(a.q3, b.q3), lerp(a.q4, b.q4),
                lerp(a.g1, b.g1), lerp(a.g2, b.g2), lerp(a.g3, b.g3), lerp(a.g4, b.g4),
                lerp(a.voicedGain, b.voicedGain),
                lerp(a.noiseGain, b.noiseGain),
                lerp(a.noiseCenterHz, b.noiseCenterHz),
                lerp(a.noiseHiHz, b.noiseHiHz),
                lerp(a.noiseQ, b.noiseQ),
                lerp(a.nasalAmount, b.nasalAmount),
                lerp(a.pitchSemi, b.pitchSemi)
            };
        }
    }
    return spec.frames[spec.numFrames - 1];
}

} // namespace wuxing
