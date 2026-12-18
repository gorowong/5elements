#include "WuXingVoiceEngine.h"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace
{

void writeWav16(const std::string& path, const std::vector<float>& left, const std::vector<float>& right, int sampleRate)
{
    std::ofstream out(path, std::ios::binary);
    const std::uint16_t numChannels = 2;
    const std::uint16_t bitsPerSample = 16;
    const std::uint32_t numSamples = static_cast<std::uint32_t>(left.size());
    const std::uint32_t dataSize = numSamples * numChannels * (bitsPerSample / 8);
    const std::uint32_t riffSize = 36 + dataSize;
    const std::uint32_t byteRate = static_cast<std::uint32_t>(sampleRate) * numChannels * (bitsPerSample / 8);
    const std::uint16_t blockAlign = numChannels * (bitsPerSample / 8);

    auto writeU32 = [&](std::uint32_t v) { out.write(reinterpret_cast<const char*>(&v), 4); };
    auto writeU16 = [&](std::uint16_t v) { out.write(reinterpret_cast<const char*>(&v), 2); };

    out.write("RIFF", 4); writeU32(riffSize); out.write("WAVE", 4);
    out.write("fmt ", 4); writeU32(16); writeU16(1); writeU16(numChannels);
    writeU32(static_cast<std::uint32_t>(sampleRate)); writeU32(byteRate);
    writeU16(blockAlign); writeU16(bitsPerSample);
    out.write("data", 4); writeU32(dataSize);

    for (std::size_t i = 0; i < left.size(); ++i)
    {
        auto toInt16 = [](float x) -> std::int16_t
        {
            const float c = std::clamp(x, -1.0f, 1.0f);
            return static_cast<std::int16_t>(std::lround(c * 32767.0f));
        };
        std::int16_t l = toInt16(left[i]);
        std::int16_t r = toInt16(right[i]);
        out.write(reinterpret_cast<const char*>(&l), 2);
        out.write(reinterpret_cast<const char*>(&r), 2);
    }
}

// Karplus-Strong-like rich plucked electric guitar test note
std::vector<float> makeGuitarTestNote(double sampleRate, float freqHz, float durationSec)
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
        buf[static_cast<std::size_t>(i)] = std::tanh(s * 0.65f) * env * 0.55f;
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

    for (int m = 0; m < 2; ++m)
    {
        const auto mode = static_cast<wuxing::VoiceMode>(m);
        const char* modeName = (m == 0) ? "Talkbox" : "Miku";

        for (int e = 0; e < 5; ++e)
        {
            const auto el = static_cast<wuxing::Element>(e);
            const auto& spec = wuxing::getSyllableSpec(el);

            engine.reset();
            wuxing::EngineParams params;
            params.element = el;
            params.mode = mode;
            params.speed = 0.48f; // Repeating on sustain
            params.echo = 0.35f;
            params.dryWet = 1.0f;
            params.inputGainDb = 3.0f;
            params.outputVolDb = 0.0f;

            // Pad 0.6s silence tail to confirm echo rings and decays cleanly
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

            if (e == 2) // Write sample 水 (seoi2) WAVs for inspection if desired
                writeWav16(std::string("test_") + modeName + "_" + spec.jyutping + ".wav", L, R, static_cast<int>(kSr));
        }
    }

    // Verify dry/wet = 0.0 passes dry guitar unchanged (scaled by outputVol)
    {
        engine.reset();
        wuxing::EngineParams params;
        params.dryWet = 0.0f;
        params.bypassed = true;
        std::vector<float> L = guitarA2;
        std::vector<float> R = guitarA2;
        engine.processStereo(L.data(), R.data(), static_cast<int>(L.size()), params);
        float maxDiff = 0.0f;
        for (std::size_t i = 0; i < L.size(); ++i)
            maxDiff = std::max(maxDiff, std::abs(L[i] - guitarA2[i]));
        if (maxDiff > 1.0e-6f)
        {
            std::cerr << "FAIL bypass check maxDiff=" << maxDiff << "\n";
            ++failures;
        }
    }

    if (failures == 0)
    {
        std::cout << "ALL 10 CANTONESE WUXING DSP TESTS + BYPASS CHECK PASSED!\n";
        return 0;
    }
    return 1;
}
