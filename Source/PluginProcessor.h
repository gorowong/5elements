#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/WuXingVoiceEngine.h"
#include <atomic>

class WuXingAudioProcessor : public juce::AudioProcessor
{
public:
    WuXingAudioProcessor();
    ~WuXingAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Lock-free telemetry for live Bagua glow & active word animation
    std::atomic<float> uiInputLevel { 0.0f };
    std::atomic<float> uiSyllablePhase { 0.0f };
    std::atomic<bool>  uiGateOpen { false };
    std::atomic<float> uiTrackedPitchHz { 0.0f };
    std::atomic<int>   uiActiveElement { 0 };

private:
    wuxing::WuXingVoiceEngine engine;

    std::atomic<float>* inputGainParam   = nullptr;
    std::atomic<float>* outputVolParam   = nullptr;
    std::atomic<float>* elementParam     = nullptr;
    std::atomic<float>* modeParam        = nullptr;
    std::atomic<float>* speedParam       = nullptr;
    std::atomic<float>* echoParam        = nullptr;
    std::atomic<float>* dryWetParam      = nullptr;
    std::atomic<float>* bypassParam      = nullptr;
    std::atomic<float>* autoModeParam    = nullptr;
    std::atomic<float>* sensitivityParam = nullptr;
    std::atomic<float>* wordModeParam    = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WuXingAudioProcessor)
};
