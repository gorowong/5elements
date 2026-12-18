#include "PluginProcessor.h"
#include "PluginEditor.h"

WuXingAudioProcessor::WuXingAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "WuXingState", createParameterLayout())
{
    inputGainParam   = apvts.getRawParameterValue("inputGain");
    outputVolParam   = apvts.getRawParameterValue("outputVol");
    elementParam     = apvts.getRawParameterValue("element");
    modeParam        = apvts.getRawParameterValue("mode");
    speedParam       = apvts.getRawParameterValue("speed");
    echoParam        = apvts.getRawParameterValue("echo");
    dryWetParam      = apvts.getRawParameterValue("dryWet");
    bypassParam      = apvts.getRawParameterValue("bypass");
    autoModeParam    = apvts.getRawParameterValue("autoMode");
    sensitivityParam = apvts.getRawParameterValue("sensitivity");
    wordModeParam    = apvts.getRawParameterValue("wordMode");
}

juce::AudioProcessorValueTreeState::ParameterLayout WuXingAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "inputGain", 1 },
        "Input Gain",
        juce::NormalisableRange<float>(-12.0f, 24.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "outputVol", 1 },
        "Output Vol",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "element", 1 },
        "WuXing Element",
        juce::StringArray {
            juce::String::fromUTF8("金 (gam1)"),
            juce::String::fromUTF8("木 (muk6)"),
            juce::String::fromUTF8("水 (seoi2)"),
            juce::String::fromUTF8("火 (fo2)"),
            juce::String::fromUTF8("土 (tou2)")
        },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "mode", 1 },
        "Voice Mode",
        juce::StringArray {
            juce::String::fromUTF8("喉管 Talkbox"),
            juce::String::fromUTF8("初音 Miku")
        },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "speed", 1 },
        "Speed",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.005f),
        0.35f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "echo", 1 },
        "Echo",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.005f),
        0.28f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "dryWet", 1 },
        "Dry/Wet",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.005f),
        0.88f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "bypass", 1 },
        "Bypass",
        false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "autoMode", 1 },
        "Auto Attack Mode",
        false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sensitivity", 1 },
        "Sensitivity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.005f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "wordMode", 1 },
        "Word Mode",
        juce::StringArray {
            juce::String::fromUTF8("指定 Selected"),
            juce::String::fromUTF8("順序 金木水火土"),
            juce::String::fromUTF8("隨機 Random")
        },
        0));

    return { params.begin(), params.end() };
}

void WuXingAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    engine.prepare(sampleRate);
}

void WuXingAudioProcessor::releaseResources()
{
    engine.reset();
}

bool WuXingAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    const auto inSet  = layouts.getMainInputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;
    if (inSet != juce::AudioChannelSet::mono() && inSet != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void WuXingAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (auto ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear(ch, 0, numSamples);

    if (numSamples <= 0 || totalNumOutputChannels <= 0)
        return;

    if (totalNumInputChannels == 1 && totalNumOutputChannels >= 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    wuxing::EngineParams params;
    params.inputGainDb = inputGainParam->load();
    params.outputVolDb = outputVolParam->load();
    params.element     = static_cast<wuxing::Element>(juce::jlimit(0, 4, static_cast<int>(std::lround(elementParam->load()))));
    params.mode        = static_cast<wuxing::VoiceMode>(juce::jlimit(0, 1, static_cast<int>(std::lround(modeParam->load()))));
    params.speed       = speedParam->load();
    params.echo        = echoParam->load();
    params.dryWet      = dryWetParam->load();
    params.bypassed    = (bypassParam->load() > 0.5f);
    params.autoMode    = (autoModeParam->load() > 0.5f);
    params.sensitivity = sensitivityParam->load();
    params.wordMode    = static_cast<wuxing::WordOrderMode>(juce::jlimit(0, 2, static_cast<int>(std::lround(wordModeParam->load()))));

    float* left  = buffer.getWritePointer(0);
    float* right = (totalNumOutputChannels >= 2) ? buffer.getWritePointer(1) : nullptr;

    engine.processStereo(left, right, numSamples, params);

    const auto snap = engine.getTelemetry();
    uiInputLevel.store(snap.inputLevel, std::memory_order_relaxed);
    uiSyllablePhase.store(snap.syllablePhase, std::memory_order_relaxed);
    uiGateOpen.store(snap.gateOpen, std::memory_order_relaxed);
    uiTrackedPitchHz.store(snap.trackedPitchHz, std::memory_order_relaxed);
    uiActiveElement.store(snap.activeElement, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* WuXingAudioProcessor::createEditor()
{
    return new WuXingAudioProcessorEditor(*this);
}

void WuXingAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void WuXingAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new WuXingAudioProcessor();
}
