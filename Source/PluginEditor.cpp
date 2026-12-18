#include "PluginEditor.h"
#include "WuXingBinaryData.h"

namespace
{

void drawChineseSealStamp(juce::Graphics& g, juce::Rectangle<float> box, const juce::String& text)
{
    g.setColour(juce::Colour(0xE8B91C1C));
    g.fillRoundedRectangle(box, 5.0f);
    g.setColour(juce::Colour(0xFFFFE598));
    g.drawRoundedRectangle(box.reduced(2.0f), 4.0f, 1.5f);

    g.setFont(wuxing::makeCjkFont(box.getHeight() * 0.42f, true));
    g.setColour(juce::Colour(0xFFFFF5D0));
    g.drawFittedText(text, box.reduced(3.0f).toNearestInt(), juce::Justification::centred, 2);
}

void drawKnobPlaque(juce::Graphics& g, juce::Rectangle<int> knobBounds,
                    const juce::String& chineseTitle, const juce::String& engSub)
{
    auto labelArea = juce::Rectangle<float>(static_cast<float>(knobBounds.getX() - 16),
                                            static_cast<float>(knobBounds.getY() - 32),
                                            static_cast<float>(knobBounds.getWidth() + 32),
                                            28.0f);

    g.setColour(juce::Colour(0xB84A0B07));
    g.fillRoundedRectangle(labelArea, 7.0f);
    g.setColour(juce::Colour(0xFFE9BA4B));
    g.drawRoundedRectangle(labelArea, 7.0f, 1.4f);

    auto cnRect = labelArea.withTrimmedBottom(9.0f);
    wuxing::drawElderMemeText(g, chineseTitle, cnRect,
                              wuxing::makeCjkFont(15.0f, true),
                              juce::Colour(0xFFFFF6B8), juce::Colour(0xFFFFC135),
                              juce::Colour(0xFF3E0603), 1.3f);

    auto enRect = labelArea.withTrimmedTop(15.0f);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.setColour(juce::Colour(0xFFFFE7A8));
    g.drawText(engSub, enRect, juce::Justification::centred, false);
}

} // namespace

WuXingAudioProcessorEditor::WuXingAudioProcessorEditor(WuXingAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&fengShuiLnf);

    backgroundArt = juce::ImageCache::getFromMemory(WuXingBinaryData::wuxing_bg_jpg,
                                                    WuXingBinaryData::wuxing_bg_jpgSize);

    configureCoinKnob(inputGainSlider, " dB");
    configureCoinKnob(speedSlider, "");
    configureCoinKnob(sensitivitySlider, "");
    configureCoinKnob(echoSlider, "");
    configureCoinKnob(dryWetSlider, "");
    configureCoinKnob(outputVolSlider, " dB");

    speedSlider.textFromValueFunction = [](double v)
    {
        if (v < 0.03)
            return juce::String::fromUTF8("單發 1-Shot");
        const double hz = 1.15 * std::pow(6.5, (v - 0.03) / 0.97);
        return juce::String(hz, 1) + " Hz";
    };
    sensitivitySlider.textFromValueFunction = [](double v)
    {
        return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%";
    };
    echoSlider.textFromValueFunction = [](double v)
    {
        return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%";
    };
    dryWetSlider.textFromValueFunction = [](double v)
    {
        return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%";
    };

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

    // Voice Mode: Talkbox vs Miku
    wireChoiceBtn(modeTalkboxBtn,   juce::String::fromUTF8("喉管 TALKBOX"), "mode", 0);
    wireChoiceBtn(modeMikuBtn,      juce::String::fromUTF8("初音 MIKU"),    "mode", 1);

    // Trigger Mode: Speed Repeat vs Auto Attack (Auto-Wah style)
    wireChoiceBtn(triggerRepeatBtn, juce::String::fromUTF8("連發 REPEAT"),  "autoMode", 0);
    wireChoiceBtn(triggerAutoBtn,   juce::String::fromUTF8("感應 AUTO"),    "autoMode", 1);

    // 3-Way Word Mode Toggle: 1 Selected | 2 Sequence 金木水火土 | 3 Random
    wireChoiceBtn(wordSelectedBtn,  juce::String::fromUTF8("1 旋鈕"),       "wordMode", 0);
    wireChoiceBtn(wordSequenceBtn,  juce::String::fromUTF8("2 順序"),       "wordMode", 1);
    wireChoiceBtn(wordRandomBtn,    juce::String::fromUTF8("3 隨機"),       "wordMode", 2);

    bypassFootBtn.setButtonText(juce::String::fromUTF8("開運啟動 ON"));
    bypassFootBtn.onClick = [this]()
    {
        if (auto* param = processor.apvts.getParameter("bypass"))
        {
            const bool nextBypass = (param->getValue() < 0.5f);
            param->beginChangeGesture();
            param->setValueNotifyingHost(nextBypass ? 1.0f : 0.0f);
            param->endChangeGesture();
        }
        syncUiFromParameters();
    };
    addAndMakeVisible(bypassFootBtn);

    setSize(860, 650);
    syncUiFromParameters();
    startTimerHz(30);
}

WuXingAudioProcessorEditor::~WuXingAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void WuXingAudioProcessorEditor::configureCoinKnob(juce::Slider& slider, const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 84, 20);
    slider.setTextValueSuffix(suffix);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
    addAndMakeVisible(slider);
}

void WuXingAudioProcessorEditor::syncUiFromParameters()
{
    const int el   = juce::jlimit(0, 4, static_cast<int>(std::lround(processor.apvts.getRawParameterValue("element")->load())));
    const int md   = juce::jlimit(0, 1, static_cast<int>(std::lround(processor.apvts.getRawParameterValue("mode")->load())));
    const int wm   = juce::jlimit(0, 2, static_cast<int>(std::lround(processor.apvts.getRawParameterValue("wordMode")->load())));
    const bool am  = processor.apvts.getRawParameterValue("autoMode")->load() > 0.5f;
    const bool bp  = processor.apvts.getRawParameterValue("bypass")->load() > 0.5f;

    cachedElement  = el;
    cachedMode     = md;
    cachedWordMode = wm;
    cachedAutoMode = am;
    cachedBypass   = bp;

    baguaSelector.setSelectedElement(el);

    auto applyBtn = [](juce::TextButton& btn, bool active, juce::Colour activeBg)
    {
        btn.setColour(juce::TextButton::buttonColourId, active ? activeBg : juce::Colour(0xC03D1009));
        btn.setColour(juce::TextButton::textColourOffId, active ? juce::Colour(0xFFFFFFFF) : juce::Colour(0xFFE7CA8C));
    };

    applyBtn(modeTalkboxBtn,   md == 0, juce::Colour(0xFF1A8A54));
    applyBtn(modeMikuBtn,      md == 1, juce::Colour(0xFFD92677));
    applyBtn(triggerRepeatBtn, !am,     juce::Colour(0xFFC26A14));
    applyBtn(triggerAutoBtn,    am,     juce::Colour(0xFF168AAD));
    applyBtn(wordSelectedBtn,  wm == 0, juce::Colour(0xFFB58014));
    applyBtn(wordSequenceBtn,  wm == 1, juce::Colour(0xFF1E8E5A));
    applyBtn(wordRandomBtn,    wm == 2, juce::Colour(0xFF9B2C9B));

    bypassFootBtn.setButtonText(bp ? juce::String::fromUTF8("已旁通 BYPASS")
                                   : juce::String::fromUTF8("開運啟動 ACTIVE"));
    bypassFootBtn.setColour(juce::TextButton::buttonColourId,
                            bp ? juce::Colour(0xD0453835) : juce::Colour(0xE8B91C1C));
    bypassFootBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFFFFF4C2));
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
    // Centerpiece 五行相生相剋 5-way rotary switch
    baguaSelector.setBounds(288, 114, 284, 284);

    // Left column (3 Feng Shui coin knobs: Input Gain, Speed, Sensitivity)
    inputGainSlider.setBounds(74, 152, 98, 102);
    speedSlider.setBounds(74, 294, 98, 102);
    sensitivitySlider.setBounds(74, 436, 98, 102);

    // Right column (3 Feng Shui coin knobs: Echo, Dry/Wet, Output Vol)
    echoSlider.setBounds(688, 152, 98, 102);
    dryWetSlider.setBounds(688, 294, 98, 102);
    outputVolSlider.setBounds(688, 436, 98, 102);

    // Bottom center switch console (fits cleanly between the two lotus corners)
    // Row 1 (y=432): 3-Way Word Order Toggle (Selected / Sequence / Random)
    wordSelectedBtn.setBounds(238, 432, 120, 32);
    wordSequenceBtn.setBounds(370, 432, 120, 32);
    wordRandomBtn.setBounds(502, 432, 120, 32);

    // Row 2 (y=496): Trigger Mode | Voice Mode | Bypass
    triggerRepeatBtn.setBounds(226, 496, 92, 32);
    triggerAutoBtn.setBounds(322, 496, 92, 32);

    modeTalkboxBtn.setBounds(428, 496, 96, 32);
    modeMikuBtn.setBounds(528, 496, 86, 32);

    bypassFootBtn.setBounds(368, 540, 124, 34);
}

void WuXingAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    if (backgroundArt.isValid())
    {
        g.drawImage(backgroundArt, bounds, juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        juce::ColourGradient fallback(juce::Colour(0xFFF6C65B), 0.0f, 0.0f,
                                      juce::Colour(0xFFAD4B19), 0.0f, bounds.getBottom(), false);
        g.setGradientFill(fallback);
        g.fillAll();
    }

    const int liveEl = (cachedWordMode == 0)
        ? cachedElement
        : juce::jlimit(0, 4, processor.uiActiveElement.load(std::memory_order_relaxed));
    const auto& theme = wuxing::getElementThemes()[static_cast<std::size_t>(liveEl)];

    juce::ColourGradient centerTint(juce::Colour(theme.glowArgb).withAlpha(0.18f),
                                    bounds.getCentreX(), 256.0f,
                                    juce::Colours::transparentBlack,
                                    bounds.getCentreX() + 260.0f, 256.0f, true);
    g.setGradientFill(centerTint);
    g.fillRect(bounds);

    // Top 長輩圖 Header & Seals
    drawChineseSealStamp(g, { 42.0f, 24.0f, 44.0f, 62.0f }, juce::String::fromUTF8("開\n運"));
    drawChineseSealStamp(g, { bounds.getWidth() - 86.0f, 24.0f, 44.0f, 62.0f }, juce::String::fromUTF8("大\n吉"));

    wuxing::drawElderMemeText(g,
                              juce::String::fromUTF8("五行效果器  WU-XING FX"),
                              { 100.0f, 14.0f, bounds.getWidth() - 200.0f, 50.0f },
                              wuxing::makeCjkFont(42.0f, true),
                              juce::Colour(0xFFFFFBCC),
                              juce::Colour(0xFFFFAE19),
                              juce::Colour(0xFF9C110A),
                              3.2f);

    const auto ribbon = juce::Rectangle<float>(178.0f, 68.0f, bounds.getWidth() - 356.0f, 26.0f);
    g.setColour(juce::Colour(0xD88F110B));
    g.fillRoundedRectangle(ribbon, 13.0f);
    g.setColour(juce::Colour(0xFFFFE27A));
    g.drawRoundedRectangle(ribbon, 13.0f, 1.8f);

    wuxing::drawElderMemeText(g,
                              juce::String::fromUTF8("☀ 早安・平安喜樂・五行調和・彈奏順利 ☀"),
                              ribbon,
                              wuxing::makeCjkFont(15.5f, true),
                              juce::Colour(0xFFFFF8C4),
                              juce::Colour(0xFFFFD147),
                              juce::Colour(0xFF470804),
                              1.2f);

    // 6 Knob Labels
    drawKnobPlaque(g, inputGainSlider.getBounds(),   juce::String::fromUTF8("輸入增益"), "INPUT GAIN");
    drawKnobPlaque(g, speedSlider.getBounds(),       juce::String::fromUTF8("語速連發"), "SPEED");
    drawKnobPlaque(g, sensitivitySlider.getBounds(), juce::String::fromUTF8("感應靈敏"), "SENSITIVITY");
    drawKnobPlaque(g, echoSlider.getBounds(),        juce::String::fromUTF8("回音仙氣"), "ECHO");
    drawKnobPlaque(g, dryWetSlider.getBounds(),      juce::String::fromUTF8("乾濕比例"), "DRY / WET");
    drawKnobPlaque(g, outputVolSlider.getBounds(),   juce::String::fromUTF8("輸出音量"), "OUTPUT VOL");

    // Word Order Switch Plaque (Row 1)
    const auto wordBox = juce::Rectangle<float>(226.0f, 404.0f, 408.0f, 66.0f);
    g.setColour(juce::Colour(0xB84A0B07));
    g.fillRoundedRectangle(wordBox, 9.0f);
    g.setColour(juce::Colour(0xFFFFD86B));
    g.drawRoundedRectangle(wordBox, 9.0f, 1.6f);
    wuxing::drawElderMemeText(g,
                              juce::String::fromUTF8("選字模式 WORD ORDER (旋鈕 / 金木水火土順序 / 隨機)"),
                              wordBox.withHeight(24.0f),
                              wuxing::makeCjkFont(13.0f, true),
                              juce::Colour(0xFFFFF6B8), juce::Colour(0xFFFFC135),
                              juce::Colour(0xFF3E0603), 1.1f);

    // Trigger & Voice Mode Plaques (Row 2)
    const auto trigBox = juce::Rectangle<float>(220.0f, 474.0f, 200.0f, 60.0f);
    g.setColour(juce::Colour(0xB84A0B07));
    g.fillRoundedRectangle(trigBox, 9.0f);
    g.setColour(juce::Colour(0xFFFFD86B));
    g.drawRoundedRectangle(trigBox, 9.0f, 1.5f);
    wuxing::drawElderMemeText(g,
                              juce::String::fromUTF8("觸發 TRIGGER"),
                              trigBox.withHeight(20.0f),
                              wuxing::makeCjkFont(12.5f, true),
                              juce::Colour(0xFFFFF6B8), juce::Colour(0xFFFFC135),
                              juce::Colour(0xFF3E0603), 1.0f);

    const auto modeBox = juce::Rectangle<float>(424.0f, 474.0f, 196.0f, 60.0f);
    g.setColour(juce::Colour(0xB84A0B07));
    g.fillRoundedRectangle(modeBox, 9.0f);
    g.setColour(juce::Colour(0xFFFFD86B));
    g.drawRoundedRectangle(modeBox, 9.0f, 1.5f);
    wuxing::drawElderMemeText(g,
                              juce::String::fromUTF8("發聲 VOICE MODE"),
                              modeBox.withHeight(20.0f),
                              wuxing::makeCjkFont(12.5f, true),
                              juce::Colour(0xFFFFF6B8), juce::Colour(0xFFFFC135),
                              juce::Colour(0xFF3E0603), 1.0f);

    // Status Jewel LED next to Bypass button
    const bool active = !cachedBypass;
    const bool talking = processor.uiGateOpen.load(std::memory_order_relaxed);
    const auto ledCenter = juce::Point<float>(348.0f, 557.0f);
    const float ledR = 9.0f;
    if (active)
    {
        g.setColour((talking ? juce::Colour(0xFFFFF066) : juce::Colour(0xFFFF3A1E)).withAlpha(0.55f));
        g.fillEllipse(ledCenter.x - ledR * 1.7f, ledCenter.y - ledR * 1.7f, ledR * 3.4f, ledR * 3.4f);
    }
    g.setColour(active ? (talking ? juce::Colour(0xFFFFEE58) : juce::Colour(0xFFFF3D1F))
                       : juce::Colour(0xFF3A1D19));
    g.fillEllipse(ledCenter.x - ledR, ledCenter.y - ledR, ledR * 2.0f, ledR * 2.0f);
    g.setColour(juce::Colour(0xFFFFE58A));
    g.drawEllipse(ledCenter.x - ledR, ledCenter.y - ledR, ledR * 2.0f, ledR * 2.0f, 1.8f);

    // Footer Dynamic 長輩圖 Blessing Banner
    const auto footer = juce::Rectangle<float>(182.0f, 590.0f, bounds.getWidth() - 364.0f, 36.0f);
    g.setColour(juce::Colour(0xD8660C08));
    g.fillRoundedRectangle(footer, 10.0f);
    g.setColour(juce::Colour(theme.glowArgb));
    g.drawRoundedRectangle(footer, 10.0f, 2.0f);

    const auto blessing = juce::String::fromUTF8("✨ 【")
                        + juce::String::fromUTF8(theme.kanji)
                        + juce::String::fromUTF8("】")
                        + juce::String::fromUTF8(theme.blessing)
                        + juce::String::fromUTF8(" ✨");

    wuxing::drawElderMemeText(g, blessing, footer,
                              wuxing::makeCjkFont(17.5f, true),
                              juce::Colour(0xFFFFFFFF),
                              juce::Colour(theme.glowArgb),
                              juce::Colour(0xFF3D0603),
                              1.6f);
}
