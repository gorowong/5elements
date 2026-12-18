#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace wuxing
{

// Real-time YIN monophonic guitar pitch tracker (75 Hz - 1350 Hz) for Korg Miku Mode
class YinPitchTracker
{
public:
    static constexpr int kWindowSize = 1024;
    static constexpr int kHalfWindow = kWindowSize / 2;
    static constexpr int kHopSize = 256;

    void prepare(double sr)
    {
        sampleRate = std::max(22050.0, sr);
        minTau = std::max(12, static_cast<int>(sampleRate / 1380.0));
        maxTau = std::min(kHalfWindow - 2, static_cast<int>(sampleRate / 72.0));
        ring.assign(kWindowSize, 0.0f);
        diff.assign(kHalfWindow, 0.0f);
        cmnd.assign(kHalfWindow, 1.0f);
        reset();
    }

    void reset()
    {
        std::fill(ring.begin(), ring.end(), 0.0f);
        writePos = 0;
        hopCounter = 0;
        detectedHz = 220.0f;
        confidence = 0.0f;
        medianIdx = 0;
        medianBuf = { 220.0f, 220.0f, 220.0f };
    }

    void pushSample(float x)
    {
        // Gentle lowpass to suppress fret buzz / upper harmonic octave confusion
        lpState += 0.24f * (x - lpState);
        ring[static_cast<std::size_t>(writePos)] = lpState;
        writePos = (writePos + 1) % kWindowSize;

        if (++hopCounter >= kHopSize)
        {
            hopCounter = 0;
            analyze();
        }
    }

    float getPitchHz() const { return detectedHz; }
    float getConfidence() const { return confidence; }

private:
    void analyze()
    {
        // Copy linearized window from ring buffer
        std::array<float, kWindowSize> buf {};
        double energy = 0.0;
        for (int i = 0; i < kWindowSize; ++i)
        {
            const float s = ring[static_cast<std::size_t>((writePos + i) % kWindowSize)];
            buf[static_cast<std::size_t>(i)] = s;
            energy += static_cast<double>(s) * static_cast<double>(s);
        }

        const float rms = std::sqrt(static_cast<float>(energy / kWindowSize));
        if (rms < 0.004f)
        {
            confidence *= 0.7f;
            return;
        }

        // Step 1 & 2: Difference function d(tau) and Cumulative Mean Normalized Difference (CMND)
        diff[0] = 0.0f;
        cmnd[0] = 1.0f;
        float runningSum = 0.0f;

        for (int tau = 1; tau <= maxTau; ++tau)
        {
            float sum = 0.0f;
            for (int j = 0; j < kHalfWindow; ++j)
            {
                const float delta = buf[static_cast<std::size_t>(j)] - buf[static_cast<std::size_t>(j + tau)];
                sum += delta * delta;
            }
            diff[static_cast<std::size_t>(tau)] = sum;
            runningSum += sum;
            cmnd[static_cast<std::size_t>(tau)] = (runningSum > 1.0e-12f)
                ? (sum * static_cast<float>(tau) / runningSum)
                : 1.0f;
        }

        // Step 3: Absolute threshold search for first clear dip
        constexpr float kThreshold = 0.18f;
        int bestTau = -1;
        for (int tau = minTau; tau < maxTau; ++tau)
        {
            if (cmnd[static_cast<std::size_t>(tau)] < kThreshold)
            {
                while (tau + 1 < maxTau && cmnd[static_cast<std::size_t>(tau + 1)] < cmnd[static_cast<std::size_t>(tau)])
                    ++tau;
                bestTau = tau;
                break;
            }
        }

        // Fallback: global minimum if slightly noisy/distorted guitar
        if (bestTau < 0)
        {
            float minVal = 1.0f;
            for (int tau = minTau; tau < maxTau; ++tau)
            {
                if (cmnd[static_cast<std::size_t>(tau)] < minVal)
                {
                    minVal = cmnd[static_cast<std::size_t>(tau)];
                    bestTau = tau;
                }
            }
            if (minVal > 0.42f || bestTau < minTau)
            {
                confidence *= 0.8f;
                return;
            }
        }

        // Step 4: Parabolic interpolation around bestTau
        float betterTau = static_cast<float>(bestTau);
        if (bestTau > minTau && bestTau + 1 < maxTau)
        {
            const float s0 = cmnd[static_cast<std::size_t>(bestTau - 1)];
            const float s1 = cmnd[static_cast<std::size_t>(bestTau)];
            const float s2 = cmnd[static_cast<std::size_t>(bestTau + 1)];
            const float denom = 2.0f * (2.0f * s1 - s2 - s0);
            if (std::abs(denom) > 1.0e-7f)
                betterTau += std::clamp((s0 - s2) / denom, -0.5f, 0.5f);
        }

        const float rawHz = static_cast<float>(sampleRate / std::max(1.0f, betterTau));
        const float conf = std::clamp(1.0f - cmnd[static_cast<std::size_t>(bestTau)], 0.0f, 1.0f);

        if (rawHz >= 72.0f && rawHz <= 1380.0f)
        {
            // 3-point median filter suppresses single-frame octave glitches
            medianBuf[static_cast<std::size_t>(medianIdx)] = rawHz;
            medianIdx = (medianIdx + 1) % 3;

            std::array<float, 3> sorted = medianBuf;
            std::sort(sorted.begin(), sorted.end());
            detectedHz = sorted[1];
            confidence = conf;
        }
    }

    double sampleRate = 48000.0;
    int minTau = 35;
    int maxTau = 500;
    std::vector<float> ring;
    std::vector<float> diff;
    std::vector<float> cmnd;
    int writePos = 0;
    int hopCounter = 0;
    float lpState = 0.0f;
    float detectedHz = 220.0f;
    float confidence = 0.0f;
    std::array<float, 3> medianBuf { 220.0f, 220.0f, 220.0f };
    int medianIdx = 0;
};

} // namespace wuxing
