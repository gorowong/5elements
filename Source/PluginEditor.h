#pragma once

#include "PluginProcessor.h"
#include "GUI/FengShuiLookAndFeel.h"
#include "GUI/BaguaSelectorComponent.h"
#include <juce_gui_basics/juce_gui_basics.h>

class WuXingAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit WuXingAudioProcessorEditor(WuXingAudioProcessor&);
    ~WuXingAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureCoinKnob(juce::Slider& slider, const juce::String& suffix);
    void syncUiFromParameters();

    WuXingAudioProcessor& processor;
    wuxing::FengShuiLookAndFeel fengShuiLnf;
    juce::Image backgroundArt;

    wuxing::BaguaSelectorComponent baguaSelector;

    juce::Slider inputGainSlider;
    juce::Slider speedSlider;
    juce::Slider echoSlider;
    juce::Slider dryWetSlider;
    juce::Slider outputVolSlider;

    juce::TextButton modeTalkboxBtn;
    juce::TextButton modeMikuBtn;
    juce::TextButton bypassFootBtn;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> inputGainAtt;
    std::unique_ptr<SliderAttachment> speedAtt;
    std::unique_ptr<SliderAttachment> echoAtt;
    std::unique_ptr<SliderAttachment> dryWetAtt;
    std::unique_ptr<SliderAttachment> outputVolAtt;

    int cachedElement = 0;
    int cachedMode = 0;
    bool cachedBypass = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WuXingAudioProcessorEditor)
};
