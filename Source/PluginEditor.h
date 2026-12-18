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
    void configureChickenKnob(wuxing::ChickenKnobSlider& slider, const juce::String& suffix);
    void syncUiFromParameters();

    WuXingAudioProcessor& processor;
    wuxing::FengShuiLookAndFeel scriptureLnf;
    juce::Image backgroundArt;

    wuxing::BaguaSelectorComponent baguaSelector;

    wuxing::ChickenKnobSlider inputGainSlider;
    wuxing::ChickenKnobSlider speedSlider;
    wuxing::ChickenKnobSlider sensitivitySlider;
    wuxing::ChickenKnobSlider echoSlider;
    wuxing::ChickenKnobSlider dryWetSlider;
    wuxing::ChickenKnobSlider outputVolSlider;

    juce::TextButton modeTalkboxBtn;
    juce::TextButton modeVocalSynthBtn;
    juce::TextButton triggerRepeatBtn;
    juce::TextButton triggerAutoBtn;
    juce::TextButton wordSelectedBtn;
    juce::TextButton wordSequenceBtn;
    juce::TextButton wordRandomBtn;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> inputGainAtt;
    std::unique_ptr<SliderAttachment> speedAtt;
    std::unique_ptr<SliderAttachment> sensitivityAtt;
    std::unique_ptr<SliderAttachment> echoAtt;
    std::unique_ptr<SliderAttachment> dryWetAtt;
    std::unique_ptr<SliderAttachment> outputVolAtt;

    int cachedElement = 0;
    int cachedMode = 0;
    int cachedWordMode = 0;
    bool cachedAutoMode = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WuXingAudioProcessorEditor)
};
