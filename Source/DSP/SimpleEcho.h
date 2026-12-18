#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace wuxing
{

// Simple warm analog-style stompbox echo controlled by a single knob [0..1]
class SimpleEcho
{
public:
    void prepare(double sr)
    {
        sampleRate = std::max(8000.0, sr);
        // 335 ms warm slapback/rhythmic pedal delay
        delaySamples = std::max(64, static_cast<int>(sampleRate * 0.335));
        buffer.assign(static_cast<std::size_t>(delaySamples + 4), 0.0f);
        // ~2.6 kHz warm BBD lowpass in feedback path
        const float fc = 2600.0f;
        lpCoeff = 1.0f - std::exp(-2.0f * 3.14159265358979323846f * fc / static_cast<float>(sampleRate));
        reset();
    }

    void reset()
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        writeIdx = 0;
        lpState = 0.0f;
    }

    // echoAmount in [0.0, 1.0]: 0 = dry/off, 1 = lush warm trailing echo
    float process(float input, float echoAmount)
    {
        const float amt = std::clamp(echoAmount, 0.0f, 1.0f);
        if (buffer.empty())
            return input;

        const std::size_t bufSize = buffer.size();
        const std::size_t readIdx = (static_cast<std::size_t>(writeIdx) + bufSize - static_cast<std::size_t>(delaySamples)) % bufSize;
        const float delayed = buffer[readIdx];

        // Warm BBD filtering + gentle soft saturation inside feedback loop
        lpState += lpCoeff * (delayed - lpState);
        if (std::abs(lpState) < 1.0e-20f)
            lpState = 0.0f;

        const float feedback = amt * 0.62f;
        const float wetMix = amt * 0.58f;

        const float toWrite = std::tanh((input + lpState * feedback) * 0.95f);
        buffer[static_cast<std::size_t>(writeIdx)] = toWrite;
        writeIdx = static_cast<int>((static_cast<std::size_t>(writeIdx) + 1) % bufSize);

        return input + lpState * wetMix;
    }

private:
    double sampleRate = 48000.0;
    int delaySamples = 16080;
    std::vector<float> buffer;
    int writeIdx = 0;
    float lpState = 0.0f;
    float lpCoeff = 0.25f;
};

} // namespace wuxing
