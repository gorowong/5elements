#include "PluginEditor.h"
#include "FiveElementsBinaryData.h"

namespace
{

void drawCinnabarSealOutline(juce::Graphics& g, juce::Rectangle<float> box, const juce::String& text)
{
    g.setColour(juce::Colour(0x16A82016));
    g.fillRoundedRectangle(box, 2.0f);
    g.setColour(juce::Colour(0xE09E1F16));
    g.drawRoundedRectangle(box, 2.0f, 2.2f);
    g.setColour(juce::Colour(0x559E1F16));
    g.drawRoundedRectangle(box.reduced(3.0f), 1.5f, 1.0f);

    g.setFont(wuxing::makeCjkFont(box.getHeight() * 0.40f, true));
    g.setColour(juce::Colour(0xE89E1F16));
    g.drawFittedText(text, box.reduced(3.0f).toNearestInt(), juce::Justification::centred, 2);
}

void drawCinnabarSealSolid(juce::Graphics& g, juce::Rectangle<float> box, const juce::String& text)
{
    g.setColour(juce::Colour(0xE49C2117));
    g.fillRoundedRectangle(box, 2.5f);
    g.setColour(juce::Colour(0xCC6E130C));
    g.drawRoundedRectangle(box, 2.5f, 1.5f);

    g.setFont(wuxing::makeCjkFont(box.getHeight() * 0.40f, true));
    g.setColour(juce::Colour(0xFFEFE0C2));
    g.drawFittedText(text, box.reduced(3.0f).toNearestInt(), juce::Justification::centred, 2);
}

void drawScriptureKnobLabel(juce::Graphics& g, juce::Rectangle<int> knobBounds,
                            const juce::String& chineseTitle, const juce::String& engSub)
{
    auto cnRect = juce::Rectangle<float>(static_cast<float>(knobBounds.getX() - 18),
                                         static_cast<float>(knobBounds.getY() - 31),
                                         static_cast<float>(knobBounds.getWidth() + 36),
                                         19.0f);
    wuxing::drawWoodblockText(g, chineseTitle, cnRect,
                              wuxing::makeCjkFont(15.5f, true),
                              juce::Colour(0xFF21150C));

    auto enRect = cnRect.translated(0.0f, 16.0f).withHeight(13.0f);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.setColour(juce::Colour(0xFF4C331E));
    g.drawText(engSub, enRect, juce::Justification::centred, false);
}

void drawWoodblockPanel(juce::Graphics& g, juce::Rectangle<float> box, const juce::String& title)
{
    g.setColour(juce::Colour(0x8CEBD9B8));
    g.fillRoundedRectangle(box, 4.0f);
    g.setColour(juce::Colour(0xB82E1E12));
    g.drawRoundedRectangle(box, 4.0f, 1.5f);
    g.setColour(juce::Colour(0x2E2E1E12));
    g.drawRoundedRectangle(box.reduced(2.5f), 3.0f, 0.9f);

    wuxing::drawWoodblockText(g, title, box.withHeight(21.0f),
                              wuxing::makeCjkFont(12.5f, true),
                              juce::Colour(0xFF21150C));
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

    // Human-readable display + natural typed-value parsing when user double-clicks a knob!
    speedSlider.textFromValueFunction = [](double v)
    {
        if (v < 0.03)
            return juce::String::fromUTF8("單發 1-Shot");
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

    // Voice Mode: Talkbox vs Vocal Synth
    wireChoiceBtn(modeTalkboxBtn,    juce::String::fromUTF8("喉管 TALKBOX"),     "mode", 0);
    wireChoiceBtn(modeVocalSynthBtn, juce::String::fromUTF8("人聲 VOCAL SYNTH"), "mode", 1);

    // Trigger Mode: Repeat vs Auto Attack
    wireChoiceBtn(triggerRepeatBtn,  juce::String::fromUTF8("連發 REPEAT"),      "autoMode", 0);
    wireChoiceBtn(triggerAutoBtn,    juce::String::fromUTF8("感應 AUTO"),        "autoMode", 1);

    // 3-Way Word Order Toggle: 1 Selected | 2 Sequence 金木水火土 | 3 Random
    wireChoiceBtn(wordSelectedBtn,   juce::String::fromUTF8("一・旋鈕"),          "wordMode", 0);
    wireChoiceBtn(wordSequenceBtn,   juce::String::fromUTF8("二・順序 金木水火土"),"wordMode", 1);
    wireChoiceBtn(wordRandomBtn,     juce::String::fromUTF8("三・隨機"),          "wordMode", 2);

    setSize(880, 660);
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
                      active ? juce::Colour(0xFF8C1C13) : juce::Colour(0xA8DFC8A0));
        btn.setColour(juce::TextButton::textColourOffId,
                      active ? juce::Colour(0xFFF9EBD0) : juce::Colour(0xFF2B1B10));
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
    // Slight right shift (+16px) honors the left thread-bound spine (線裝書) of the ancient scripture!
    baguaSelector.setBounds(306, 128, 300, 300);

    // Left Vintage Chicken-Head Knobs (Input Gain, Speed, Sensitivity)
    inputGainSlider.setBounds(132, 166, 98, 102);
    speedSlider.setBounds(132, 304, 98, 102);
    sensitivitySlider.setBounds(132, 442, 98, 102);

    // Right Vintage Chicken-Head Knobs (Echo, Dry/Wet, Output Gain)
    echoSlider.setBounds(682, 166, 98, 102);
    dryWetSlider.setBounds(682, 304, 98, 102);
    outputVolSlider.setBounds(682, 442, 98, 102);

    // Lower Center Switch Deck (cleanly seated inside the double-line woodblock border, no Bypass button)
    wordSelectedBtn.setBounds(268, 464, 92, 28);
    wordSequenceBtn.setBounds(366, 464, 174, 28);
    wordRandomBtn.setBounds(546, 464, 92, 28);

    triggerRepeatBtn.setBounds(266, 524, 88, 28);
    triggerAutoBtn.setBounds(358, 524, 84, 28);

    modeTalkboxBtn.setBounds(458, 524, 92, 28);
    modeVocalSynthBtn.setBounds(554, 524, 92, 28);
}

void WuXingAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // 1. Real photographed 1000-year-old ancient Chinese scripture background (古籍經書)
    if (backgroundArt.isValid())
    {
        g.drawImage(backgroundArt, bounds, juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.fillAll(juce::Colour(0xFFC8AD84));
    }

    const int liveEl = (cachedWordMode == 0)
        ? cachedElement
        : juce::jlimit(0, 4, processor.uiActiveElement.load(std::memory_order_relaxed));
    const auto& theme = wuxing::getElementThemes()[static_cast<std::size_t>(liveEl)];

    // 2. Ancient Woodblock Scripture Header + Weathered Cinnabar Stone Seals
    drawCinnabarSealOutline(g, { 132.0f, 64.0f, 44.0f, 56.0f }, juce::String::fromUTF8("古法\n煉音"));
    drawCinnabarSealSolid(g,   { 734.0f, 64.0f, 44.0f, 56.0f }, juce::String::fromUTF8("五音\n秘笈"));

    wuxing::drawWoodblockText(g,
                              juce::String::fromUTF8("五行   5 ELEMENTS"),
                              { 186.0f, 54.0f, 540.0f, 44.0f },
                              wuxing::makeCjkFont(38.0f, true),
                              juce::Colour(0xFF21150C));

    const auto subRect = juce::Rectangle<float>(258.0f, 99.0f, 396.0f, 22.0f);
    g.setColour(juce::Colour(0x883A2515));
    g.drawHorizontalLine(static_cast<int>(subRect.getY()), subRect.getX(), subRect.getRight());
    g.drawHorizontalLine(static_cast<int>(subRect.getBottom()), subRect.getX(), subRect.getRight());

    wuxing::drawWoodblockText(g,
                              juce::String::fromUTF8("《古本粵韻發聲經》・金木水火土・音律調和"),
                              subRect,
                              wuxing::makeCjkFont(14.0f, true),
                              juce::Colour(0xFF9C2016));

    // 3. Woodblock Ink Knob Labels
    drawScriptureKnobLabel(g, inputGainSlider.getBounds(),   juce::String::fromUTF8("輸入增益"), "INPUT GAIN");
    drawScriptureKnobLabel(g, speedSlider.getBounds(),       juce::String::fromUTF8("語速連發"), "SPEED");
    drawScriptureKnobLabel(g, sensitivitySlider.getBounds(), juce::String::fromUTF8("感應靈敏"), "SENSITIVITY");
    drawScriptureKnobLabel(g, echoSlider.getBounds(),        juce::String::fromUTF8("回音仙氣"), "ECHO");
    drawScriptureKnobLabel(g, dryWetSlider.getBounds(),      juce::String::fromUTF8("乾濕比例"), "DRY / WET");
    drawScriptureKnobLabel(g, outputVolSlider.getBounds(),   juce::String::fromUTF8("輸出增益"), "OUTPUT GAIN");

    // 4. Lower Woodblock Switch Panels
    drawWoodblockPanel(g, { 260.0f, 438.0f, 386.0f, 58.0f }, juce::String::fromUTF8("選字模式・WORD ORDER"));
    drawWoodblockPanel(g, { 260.0f, 500.0f, 188.0f, 56.0f }, juce::String::fromUTF8("觸發・TRIGGER"));
    drawWoodblockPanel(g, { 452.0f, 500.0f, 200.0f, 56.0f }, juce::String::fromUTF8("發聲・VOICE"));

    // 5. Bottom Ancient Scripture Element Colophon
    const auto footer = juce::Rectangle<float>(232.0f, 566.0f, 448.0f, 28.0f);
    g.setColour(juce::Colour(0x883A2413));
    g.drawHorizontalLine(static_cast<int>(footer.getY()), footer.getX(), footer.getRight());
    g.drawHorizontalLine(static_cast<int>(footer.getBottom()), footer.getX(), footer.getRight());

    const auto maxim = juce::String::fromUTF8("【")
                     + juce::String::fromUTF8(theme.kanji)
                     + juce::String::fromUTF8("・")
                     + juce::String(theme.jyutping)
                     + juce::String::fromUTF8("】")
                     + juce::String::fromUTF8(theme.blessing);

    wuxing::drawWoodblockText(g, maxim, footer,
                              wuxing::makeCjkFont(15.5f, true),
                              juce::Colour(0xFF21150C));
}
