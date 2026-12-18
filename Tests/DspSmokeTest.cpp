#include "FiveElementsVoiceEngine.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <set>
#include <string>
#include <vector>

namespace
{

std::vector<float> makeGuitarTestNote(double sampleRate, float freqHz, float durationSec, float amp = 0.55f)
{
    const int n = static_cast<int>(sampleRate * durationSec);
    std::vector<float> buf(static_cast<std::size_t>(n), 0.0f);
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i / sampleRate);
        const float env = (t < 0.008f ? t / 0.008f : std::exp(-(t - 0.008f) * 1.15f));
        float s = 0.0f;
        for (int h = 1; h <= 10; ++h)
        {
            const float decay = std::exp(-t * 0.45f * static_cast<float>(h));
            s += (1.0f / static_cast<float>(h)) * decay * std::sin(6.2831853f * freqHz * static_cast<float>(h) * t);
        }
        buf[static_cast<std::size_t>(i)] = std::tanh(s * 0.65f) * env * amp;
    }
    return buf;
}

} // namespace

int main()
{
    constexpr double kSr = 48000.0;
    wuxing::WuXingVoiceEngine engine;
    engine.prepare(kSr);

    const std::vector<float> guitarA2 = makeGuitarTestNote(kSr, 110.0f, 1.4f);
    const std::vector<float> guitarE3 = makeGuitarTestNote(kSr, 164.81f, 1.4f);

    int failures = 0;

    // 1. All 5 Cantonese elements in Talkbox & Vocal Synth modes
    for (int m = 0; m < 2; ++m)
    {
        const auto mode = static_cast<wuxing::VoiceMode>(m);
        const char* modeName = (m == 0) ? "Talkbox" : "VocalSynth";

        for (int e = 0; e < 5; ++e)
        {
            const auto el = static_cast<wuxing::Element>(e);
            const auto& spec = wuxing::getSyllableSpec(el);

            engine.reset();
            wuxing::EngineParams params;
            params.element = el;
            params.mode = mode;
            params.speed = 0.48f;
            params.echo = 0.35f;
            params.dryWet = 1.0f;
            params.inputGainDb = 3.0f;
            params.outputVolDb = 0.0f;

            const std::size_t totalN = guitarA2.size() + static_cast<std::size_t>(kSr * 0.6);
            std::vector<float> L(totalN, 0.0f), R(totalN, 0.0f);
            const auto& src = (e % 2 == 0) ? guitarA2 : guitarE3;
            std::copy(src.begin(), src.end(), L.begin());
            std::copy(src.begin(), src.end(), R.begin());

            constexpr int kBlock = 256;
            for (std::size_t pos = 0; pos < totalN; pos += kBlock)
            {
                const int n = static_cast<int>(std::min<std::size_t>(kBlock, totalN - pos));
                engine.processStereo(L.data() + pos, R.data() + pos, n, params);
            }

            float peak = 0.0f;
            double sumSq = 0.0;
            bool badSample = false;
            for (std::size_t i = 0; i < totalN; ++i)
            {
                if (!std::isfinite(L[i]) || !std::isfinite(R[i]))
                    badSample = true;
                peak = std::max(peak, std::max(std::abs(L[i]), std::abs(R[i])));
                sumSq += static_cast<double>(L[i]) * static_cast<double>(L[i]);
            }
            const float rms = std::sqrt(static_cast<float>(sumSq / static_cast<double>(totalN)));
            const auto tele = engine.getTelemetry();

            std::cout << "[" << modeName << "] " << spec.kanji << " (" << spec.jyutping << ")"
                      << " peak=" << peak << " rms=" << rms
                      << " trackedHz=" << tele.trackedPitchHz << "\n";

            if (badSample || peak < 0.05f || peak > 1.01f || rms < 0.005f)
            {
                std::cerr << "FAIL on " << modeName << " " << spec.jyutping << "\n";
                ++failures;
            }
        }
    }

    // 2. Auto Mode + Sensitivity check
    {
        const auto softPick = makeGuitarTestNote(kSr, 196.0f, 0.35f, 0.028f);
        engine.reset();
        wuxing::EngineParams lowSens;
        lowSens.autoMode = true;
        lowSens.sensitivity = 0.05f;
        std::vector<float> L1 = softPick, R1 = softPick;
        engine.processStereo(L1.data(), R1.data(), static_cast<int>(L1.size()), lowSens);
        const bool openedLow = engine.getTelemetry().gateOpen;

        engine.reset();
        wuxing::EngineParams highSens;
        highSens.autoMode = true;
        highSens.sensitivity = 0.90f;
        std::vector<float> L2 = softPick, R2 = softPick;
        engine.processStereo(L2.data(), R2.data(), static_cast<int>(L2.size()), highSens);
        const bool openedHigh = engine.getTelemetry().gateOpen;

        std::cout << "[AutoSens] softPick lowSensGate=" << openedLow << " highSensGate=" << openedHigh << "\n";
        if (openedLow || !openedHigh)
        {
            std::cerr << "FAIL Auto Mode sensitivity discrimination\n";
            ++failures;
        }
    }

    // 3. Auto Mode + Sequence (金木水火土 repeat)
    {
        engine.reset();
        wuxing::EngineParams seqParams;
        seqParams.autoMode = true;
        seqParams.sensitivity = 0.65f;
        seqParams.wordMode = wuxing::WordOrderMode::Sequence;

        const auto strum = makeGuitarTestNote(kSr, 146.83f, 0.25f, 0.55f);
        const std::vector<float> silence(static_cast<std::size_t>(kSr * 0.28), 0.0f);
        std::vector<int> observed;

        for (int hit = 0; hit < 6; ++hit)
        {
            std::vector<float> L = strum, R = strum;
            engine.processStereo(L.data(), R.data(), static_cast<int>(L.size()), seqParams);
            observed.push_back(engine.getTelemetry().activeElement);

            std::vector<float> sL = silence, sR = silence;
            engine.processStereo(sL.data(), sR.data(), static_cast<int>(sL.size()), seqParams);
        }

        const std::vector<int> expected = { 0, 1, 2, 3, 4, 0 };
        std::cout << "[Sequence] observed=";
        for (int v : observed) std::cout << v << " ";
        std::cout << "\n";
        if (observed != expected)
        {
            std::cerr << "FAIL Sequence order mismatch!\n";
            ++failures;
        }
    }

    // 4. Random Word Mode
    {
        engine.reset();
        wuxing::EngineParams rndParams;
        rndParams.autoMode = true;
        rndParams.sensitivity = 0.65f;
        rndParams.wordMode = wuxing::WordOrderMode::Random;

        const auto strum = makeGuitarTestNote(kSr, 196.0f, 0.20f, 0.55f);
        const std::vector<float> silence(static_cast<std::size_t>(kSr * 0.25), 0.0f);
        std::set<int> seen;
        int prev = -1;
        bool backToBackDup = false;

        for (int hit = 0; hit < 16; ++hit)
        {
            std::vector<float> L = strum, R = strum;
            engine.processStereo(L.data(), R.data(), static_cast<int>(L.size()), rndParams);
            const int cur = engine.getTelemetry().activeElement;
            if (cur == prev) backToBackDup = true;
            prev = cur;
            seen.insert(cur);

            std::vector<float> sL = silence, sR = silence;
            engine.processStereo(sL.data(), sR.data(), static_cast<int>(sL.size()), rndParams);
        }

        std::cout << "[Random] uniqueElements=" << seen.size() << " backToBackDup=" << backToBackDup << "\n";
        if (seen.size() < 4 || backToBackDup)
        {
            std::cerr << "FAIL Random word mode check\n";
            ++failures;
        }
    }

    // 5. Extreme ±24 dB Input & Output Gain stability check (zero NaNs, soft-limited safely <= 1.0)
    {
        engine.reset();
        wuxing::EngineParams hotParams;
        hotParams.inputGainDb = 24.0f;
        hotParams.outputVolDb = 24.0f;
        hotParams.dryWet = 0.5f;
        std::vector<float> L = guitarA2, R = guitarA2;
        engine.processStereo(L.data(), R.data(), static_cast<int>(L.size()), hotParams);
        float maxVal = 0.0f;
        bool bad = false;
        for (float v : L)
        {
            if (!std::isfinite(v)) bad = true;
            maxVal = std::max(maxVal, std::abs(v));
        }
        std::cout << "[Gain24dB] maxVal=" << maxVal << " finite=" << (!bad) << "\n";
        if (bad || maxVal > 1.01f)
        {
            std::cerr << "FAIL +24 dB gain ceiling check\n";
            ++failures;
        }
    }

    if (failures == 0)
    {
        std::cout << "ALL 5 ELEMENTS CANTONESE DSP TESTS (10 ELEMENTS + AUTO/SENS + SEQUENCE + RANDOM + ±24dB) PASSED!\n";
        return 0;
    }
    return 1;
}
