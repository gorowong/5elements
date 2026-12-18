#include "PluginEditor.h"
#include "FiveElementsBinaryData.h"

namespace
{

void drawCinnabarSealOutline(juce::Graphics& g, juce::Rectangle<float> box, const juce::String& text)
{
    g.setColour(juce::Colour(0x16A82016));
    g.fillRoundedRectangle(box, 2.0f);
    g.setColour(juce::Colour(0xE09E1F16));
    g.drawRoundedRectangle(box, 2.0f, 1.8f);
    g.setFont(wuxing::makeCjkFont(13.0f));
    g.setColour(juce::Colour(0xE89E1F16));
    g.drawText(text, box.reduced(2.0f), juce::Justification::centred, false);
}

void drawCinnabarSealSolid(juce::Graphics& g, juce::Rectangle<float> box, const juce::String& text)
{
    g.setColour(juce::Colour(0xE49C2117));
    g.fillRoundedRectangle(box, 2.0f);
    g.setColour(juce::Colour(0xCC6E130C));
    g.drawRoundedRectangle(box, 2.0f, 1.4f);
    g.setFont(wuxing::makeCjkFont(13.0f));
    g.setColour(juce::Colour(0xFFEFE0C2));
    g.drawText(text, box.reduced(2.0f), juce::Justification::centred, false);
}

void drawScriptureKnobLabel(juce::Graphics& g, juce::Rectangle<int> knobBounds,
                            const juce::String& chineseTitle, const juce::String& engSub)
{
    auto washBox = juce::Rectangle<float>(static_cast<float>(knobBounds.getX() - 16),
                                          static_cast<float>(knobBounds.getY() - 28),
                                          static_cast<float>(knobBounds.getWidth() + 32),
                                          27.0f);

    juce::ColourGradient wash(juce::Colour(0xD8E8D5B0), washBox.getCentreX(), washBox.getCentreY(),
                              juce::Colour(0x00E8D5B0), washBox.getRight(), washBox.getCentreY(), true);
    g.setGradientFill(wash);
    g.fillRoundedRectangle(washBox, 10.0f);

    wuxing::drawWoodblockText(g, chineseTitle, washBox.withHeight(16.0f),
                              wuxing::makeCjkFont(14.5f),
                              juce::Colour(0xFF1C1108));

    wuxing::drawWoodblockText(g, engSub, washBox.withTrimmedTop(14.0f),
                              wuxing::makeEnglishBrushFont(11.0f),
                              juce::Colour(0xFF3E2613));
}

void drawCompactSwitchBox(juce::Graphics& g, juce::Rectangle<float> box,
                          const juce::String& cnTitle, const juce::String& enTitle)
{
    g.setColour(juce::Colour(0xA8EBD9B8));
    g.fillRoundedRectangle(box, 4.0f);
    g.setColour(juce::Colour(0xB82E1E12));
    g.drawRoundedRectangle(box, 4.0f, 1.4f);

    auto hdr = box.withHeight(18.0f);
    const float mid = hdr.getCentreX();
    wuxing::drawWoodblockText(g, cnTitle + juce::String::fromUTF8("・"),
                              hdr.withRight(mid + 4.0f),
                              wuxing::makeCjkFont(12.0f),
                              juce::Colour(0xFF1C1108),
                              juce::Justification::centredRight);
    wuxing::drawWoodblockText(g, enTitle,
                              hdr.withLeft(mid + 2.0f),
                              wuxing::makeEnglishBrushFont(10.5f),
                              juce::Colour(0xFF3E2613),
                              juce::Justification::centredLeft);
}

} // namespace

WuXingAudioProcessorEditor::WuXingAudioProcessorEditor(WuXingAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&scriptureLnf);

    backgroundArt = juce::ImageCache::getFromMemory(FiveElementsBinaryData::ancient_scripture_bg_jpg,
                                                    FiveElementsBinaryData::ancient_scripture_bg_jpgSize);

    configureChickenKnob(inputGainSlider, " dB");
    configureChickenKnob(speedSlider, "");
    configureChickenKnob(sensitivitySlider, "");
    configureChickenKnob(echoSlider, "");
    configureChickenKnob(dryWetSlider, "");
    configureChickenKnob(outputVolSlider, " dB");

    speedSlider.textFromValueFunction = [](double v)
    {
        if (v < 0.03)
            return juce::String("1-Shot");
        const double hz = 1.15 * std::pow(6.5, (v - 0.03) / 0.97);
        return juce::String(hz, 1) + " Hz";
    };
    speedSlider.valueFromTextFunction = [](const juce::String& text) -> double
    {
        const auto trimmed = text.trim().toLowerCase();
        const double num = trimmed.getDoubleValue();
        if (trimmed.containsChar('%'))
            return juce::jlimit(0.0, 1.0, num * 0.01);
        if (num <= 0.05)
            return 0.0;
        if (num >= 1.0 && num <= 10.0)
        {
            const double norm = 0.03 + 0.97 * (std::log(std::max(1.15, num) / 1.15) / std::log(6.5));
            return juce::jlimit(0.03, 1.0, norm);
        }
        return juce::jlimit(0.0, 1.0, num);
    };

    auto configurePercentParser = [](wuxing::ChickenKnobSlider& s)
    {
        s.textFromValueFunction = [](double v)
        {
            return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%";
        };
        s.valueFromTextFunction = [](const juce::String& text) -> double
        {
            const double num = text.trim().getDoubleValue();
            return juce::jlimit(0.0, 1.0, (num > 1.0) ? (num * 0.01) : num);
        };
    };

    configurePercentParser(sensitivitySlider);
    configurePercentParser(echoSlider);
    configurePercentParser(dryWetSlider);

    inputGainAtt   = std::make_unique<SliderAttachment>(processor.apvts, "inputGain", inputGainSlider);
    speedAtt       = std::make_unique<SliderAttachment>(processor.apvts, "speed", speedSlider);
    sensitivityAtt = std::make_unique<SliderAttachment>(processor.apvts, "sensitivity", sensitivitySlider);
    echoAtt        = std::make_unique<SliderAttachment>(processor.apvts, "echo", echoSlider);
    dryWetAtt      = std::make_unique<SliderAttachment>(processor.apvts, "dryWet", dryWetSlider);
    outputVolAtt   = std::make_unique<SliderAttachment>(processor.apvts, "outputVol", outputVolSlider);

    addAndMakeVisible(baguaSelector);
    baguaSelector.onElementSelected = [this](int idx)
    {
        if (auto* param = processor.apvts.getParameter("element"))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(idx)));
            param->endChangeGesture();
        }
        cachedElement = idx;
        repaint();
    };

    auto wireChoiceBtn = [this](juce::TextButton& btn, const juce::String& label, const juce::String& paramId, int val)
    {
        btn.setButtonText(label);
        btn.setClickingTogglesState(false);
        btn.onClick = [this, paramId, val]()
        {
            if (auto* param = processor.apvts.getParameter(paramId))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(val)));
                param->endChangeGesture();
            }
            syncUiFromParameters();
        };
        addAndMakeVisible(btn);
    };

    wireChoiceBtn(modeTalkboxBtn,    juce::String::fromUTF8("喉管 TALKBOX"), "mode", 0);
    wireChoiceBtn(modeVocalSynthBtn, juce::String::fromUTF8("合成 SYNTH"),   "mode", 1);

    wireChoiceBtn(triggerRepeatBtn,  juce::String::fromUTF8("連發 REPEAT"),  "autoMode", 0);
    wireChoiceBtn(triggerAutoBtn,    juce::String::fromUTF8("感應 AUTO"),    "autoMode", 1);

    wireChoiceBtn(wordSelectedBtn,   juce::String::fromUTF8("旋鈕 SELECT"),  "wordMode", 0);
    wireChoiceBtn(wordSequenceBtn,   juce::String::fromUTF8("順序 SEQ"),     "wordMode", 1);
    wireChoiceBtn(wordRandomBtn,     juce::String::fromUTF8("隨機 RANDOM"),  "wordMode", 2);

    // Compact half-height wide ancient scroll proportions (960 x 390)!
    setSize(960, 390);
    syncUiFromParameters();
    startTimerHz(30);
}

WuXingAudioProcessorEditor::~WuXingAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void WuXingAudioProcessorEditor::configureChickenKnob(wuxing::ChickenKnobSlider& slider, const juce::String& suffix)
{
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 17);
    slider.setTextValueSuffix(suffix);
    slider.setTooltip("Drag to adjust, or double-click to type an exact value");
    addAndMakeVisible(slider);
}

void WuXingAudioProcessorEditor::syncUiFromParameters()
{
    const int el   = juce::jlimit(0, 4, static_cast<int>(std::lround(processor.apvts.getRawParameterValue("element")->load())));
    const int md   = juce::jlimit(0, 1, static_cast<int>(std::lround(processor.apvts.getRawParameterValue("mode")->load())));
    const int wm   = juce::jlimit(0, 2, static_cast<int>(std::lround(processor.apvts.getRawParameterValue("wordMode")->load())));
    const bool am  = processor.apvts.getRawParameterValue("autoMode")->load() > 0.5f;

    cachedElement  = el;
    cachedMode     = md;
    cachedWordMode = wm;
    cachedAutoMode = am;

    baguaSelector.setSelectedElement(el);

    auto applyVintageBtn = [](juce::TextButton& btn, bool active)
    {
        btn.setColour(juce::TextButton::buttonColourId,
                      active ? juce::Colour(0xFF8C1C13) : juce::Colour(0xC0DFC8A0));
        btn.setColour(juce::TextButton::textColourOffId,
                      active ? juce::Colour(0xFFF9EBD0) : juce::Colour(0xFF26170D));
    };

    applyVintageBtn(modeTalkboxBtn,    md == 0);
    applyVintageBtn(modeVocalSynthBtn, md == 1);
    applyVintageBtn(triggerRepeatBtn,  !am);
    applyVintageBtn(triggerAutoBtn,     am);
    applyVintageBtn(wordSelectedBtn,   wm == 0);
    applyVintageBtn(wordSequenceBtn,   wm == 1);
    applyVintageBtn(wordRandomBtn,     wm == 2);
}

void WuXingAudioProcessorEditor::timerCallback()
{
    syncUiFromParameters();
    baguaSelector.setLiveTelemetry(processor.uiInputLevel.load(std::memory_order_relaxed),
                                   processor.uiSyllablePhase.load(std::memory_order_relaxed),
                                   processor.uiGateOpen.load(std::memory_order_relaxed),
                                   processor.uiActiveElement.load(std::memory_order_relaxed),
                                   cachedWordMode);
    repaint();
}

void WuXingAudioProcessorEditor::resized()
{
    // Safe bright parchment inner frame of the 16:9 wide ancient scroll: x=[94..882], y=[46..346]
    // Left 2x2 Deck: Input Gain + Speed (top), Sensitivity + Trigger switch (bottom)
    inputGainSlider.setBounds(118, 118, 78, 82);
    speedSlider.setBounds(238, 118, 78, 82);
    sensitivitySlider.setBounds(118, 246, 78, 82);

    triggerRepeatBtn.setBounds(226, 264, 102, 24);
    triggerAutoBtn.setBounds(226, 293, 102, 24);

    // Center: 五行相生相剋 Yin-Yang Rotary Wheel + compact 3-way Word Order toggle below
    baguaSelector.setBounds(378, 86, 224, 224);

    wordSelectedBtn.setBounds(354, 314, 90, 26);
    wordSequenceBtn.setBounds(447, 314, 86, 26);
    wordRandomBtn.setBounds(536, 314, 92, 26);

    // Right 2x2 Deck: Echo + Output Gain (top), Voice switch + Dry/Wet (bottom)
    echoSlider.setBounds(650, 118, 78, 82);
    outputVolSlider.setBounds(770, 118, 78, 82);

    modeTalkboxBtn.setBounds(644, 264, 102, 24);
    modeVocalSynthBtn.setBounds(644, 293, 102, 24);
    dryWetSlider.setBounds(770, 246, 78, 82);
}

void WuXingAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    if (backgroundArt.isValid())
        g.drawImage(backgroundArt, bounds, juce::RectanglePlacement::stretchToFit);
    else
        g.fillAll(juce::Colour(0xFFC8AD84));

    const int liveEl = (cachedWordMode == 0)
        ? cachedElement
        : juce::jlimit(0, 4, processor.uiActiveElement.load(std::memory_order_relaxed));
    const auto& theme = wuxing::getElementThemes()[static_cast<std::size_t>(liveEl)];

    // Slim single-row header cleanly inside the top woodblock border (y=48..84)
    drawCinnabarSealOutline(g, { 108.0f, 52.0f, 68.0f, 24.0f }, juce::String::fromUTF8("古法煉音"));
    drawCinnabarSealSolid(g,   { 802.0f, 52.0f, 68.0f, 24.0f }, juce::String::fromUTF8("五音秘笈"));

    wuxing::drawWoodblockText(g,
                              juce::String::fromUTF8("五行"),
                              { 188.0f, 47.0f, 96.0f, 32.0f },
                              wuxing::makeCjkFont(30.0f),
                              juce::Colour(0xFF1C1108),
                              juce::Justification::centredRight);

    wuxing::drawWoodblockText(g,
                              "5 ELEMENTS",
                              { 294.0f, 50.0f, 178.0f, 28.0f },
                              wuxing::makeEnglishBrushFont(23.0f),
                              juce::Colour(0xFF9B1E14),
                              juce::Justification::centredLeft);

    const auto maxim = juce::String::fromUTF8("【")
                     + juce::String::fromUTF8(theme.kanji)
                     + juce::String::fromUTF8("】")
                     + juce::String::fromUTF8(theme.blessing);
    wuxing::drawWoodblockText(g, maxim,
                              { 474.0f, 53.0f, 320.0f, 22.0f },
                              wuxing::makeCjkFont(14.0f),
                              juce::Colour(0xFF28190E),
                              juce::Justification::centredLeft);

    // 6 Hand-Brushed Knob Labels (cleanly clear of borders & knobs)
    drawScriptureKnobLabel(g, inputGainSlider.getBounds(),   juce::String::fromUTF8("輸入增益"), "INPUT GAIN");
    drawScriptureKnobLabel(g, speedSlider.getBounds(),       juce::String::fromUTF8("語速連發"), "SPEED");
    drawScriptureKnobLabel(g, sensitivitySlider.getBounds(), juce::String::fromUTF8("感應靈敏"), "SENSITIVITY");
    drawScriptureKnobLabel(g, echoSlider.getBounds(),        juce::String::fromUTF8("回音仙氣"), "ECHO");
    drawScriptureKnobLabel(g, dryWetSlider.getBounds(),      juce::String::fromUTF8("乾濕比例"), "DRY / WET");
    drawScriptureKnobLabel(g, outputVolSlider.getBounds(),   juce::String::fromUTF8("輸出增益"), "OUTPUT GAIN");

    // Compact Woodblock Switch Boxes (symmetrically flanking the center 五行 wheel!)
    drawCompactSwitchBox(g, { 218.0f, 240.0f, 118.0f, 84.0f }, juce::String::fromUTF8("觸發"), "TRIGGER");
    drawCompactSwitchBox(g, { 636.0f, 240.0f, 118.0f, 84.0f }, juce::String::fromUTF8("發聲"), "VOICE");
}
