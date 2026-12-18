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
                                            static_cast<float>(knobBounds.getY() - 34),
                                            static_cast<float>(knobBounds.getWidth() + 32),
                                            30.0f);

    g.setColour(juce::Colour(0xB84A0B07));
    g.fillRoundedRectangle(labelArea, 7.0f);
    g.setColour(juce::Colour(0xFFE9BA4B));
    g.drawRoundedRectangle(labelArea, 7.0f, 1.4f);

    auto cnRect = labelArea.withTrimmedBottom(10.0f);
    wuxing::drawElderMemeText(g, chineseTitle, cnRect,
                              wuxing::makeCjkFont(16.0f, true),
                              juce::Colour(0xFFFFF6B8), juce::Colour(0xFFFFC135),
                              juce::Colour(0xFF3E0603), 1.4f);

    auto enRect = labelArea.withTrimmedTop(16.0f);
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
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
    configureCoinKnob(outputVolSlider, " dB");
    configureCoinKnob(speedSlider, "");
    configureCoinKnob(echoSlider, "");
    configureCoinKnob(dryWetSlider, "");

    speedSlider.textFromValueFunction = [](double v)
    {
        if (v < 0.03)
            return juce::String::fromUTF8("單發 1-Shot");
        const double hz = 1.15 * std::pow(6.5, (v - 0.03) / 0.97);
        return juce::String(hz, 1) + " Hz";
    };
    echoSlider.textFromValueFunction = [](double v)
    {
        return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%";
    };
    dryWetSlider.textFromValueFunction = [](double v)
    {
        return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%";
    };

    inputGainAtt = std::make_unique<SliderAttachment>(processor.apvts, "inputGain", inputGainSlider);
    outputVolAtt = std::make_unique<SliderAttachment>(processor.apvts, "outputVol", outputVolSlider);
    speedAtt     = std::make_unique<SliderAttachment>(processor.apvts, "speed", speedSlider);
    echoAtt      = std::make_unique<SliderAttachment>(processor.apvts, "echo", echoSlider);
    dryWetAtt    = std::make_unique<SliderAttachment>(processor.apvts, "dryWet", dryWetSlider);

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

    auto styleModeBtn = [this](juce::TextButton& btn, const juce::String& label, int modeVal)
    {
        btn.setButtonText(label);
        btn.setClickingTogglesState(false);
        btn.onClick = [this, modeVal]()
        {
            if (auto* param = processor.apvts.getParameter("mode"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeVal)));
                param->endChangeGesture();
            }
            cachedMode = modeVal;
            syncUiFromParameters();
        };
        addAndMakeVisible(btn);
    };

    styleModeBtn(modeTalkboxBtn, juce::String::fromUTF8("喉管 TALKBOX"), 0);
    styleModeBtn(modeMikuBtn,    juce::String::fromUTF8("初音 MIKU"),    1);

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

    setSize(820, 620);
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
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 88, 22);
    slider.setTextValueSuffix(suffix);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
    addAndMakeVisible(slider);
}

void WuXingAudioProcessorEditor::syncUiFromParameters()
{
    const int el = juce::jlimit(0, 4, static_cast<int>(std::lround(processor.apvts.getRawParameterValue("element")->load())));
    const int md = juce::jlimit(0, 1, static_cast<int>(std::lround(processor.apvts.getRawParameterValue("mode")->load())));
    const bool bp = processor.apvts.getRawParameterValue("bypass")->load() > 0.5f;

    cachedElement = el;
    cachedMode = md;
    cachedBypass = bp;

    baguaSelector.setSelectedElement(el);

    auto applyModeLook = [](juce::TextButton& btn, bool active, juce::Colour activeBg)
    {
        btn.setColour(juce::TextButton::buttonColourId, active ? activeBg : juce::Colour(0xC03D1009));
        btn.setColour(juce::TextButton::textColourOffId, active ? juce::Colour(0xFFFFFFFF) : juce::Colour(0xFFE7CA8C));
    };

    applyModeLook(modeTalkboxBtn, md == 0, juce::Colour(0xFF1A8A54));
    applyModeLook(modeMikuBtn,    md == 1, juce::Colour(0xFFD92677));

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
                                   processor.uiGateOpen.load(std::memory_order_relaxed));
    repaint();
}

void WuXingAudioProcessorEditor::resized()
{
    // Centerpiece 八卦羅盤 5-way element wheel
    baguaSelector.setBounds(268, 120, 284, 284);

    // Left Feng Shui coin knobs
    inputGainSlider.setBounds(82, 166, 106, 114);
    speedSlider.setBounds(82, 326, 106, 114);

    // Right Feng Shui coin knobs
    echoSlider.setBounds(632, 166, 106, 114);
    dryWetSlider.setBounds(632, 326, 106, 114);

    // Bottom center console (keeps bottom-left & bottom-right lotus artwork proudly visible!)
    outputVolSlider.setBounds(216, 444, 96, 102);

    modeTalkboxBtn.setBounds(336, 448, 148, 36);
    modeMikuBtn.setBounds(336, 492, 148, 36);

    bypassFootBtn.setBounds(504, 464, 124, 54);
}

void WuXingAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // 1. Background: 風水蓮花祥雲金光長輩圖 artwork!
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

    // Subtle element aura glaze over central field
    const auto& theme = wuxing::getElementThemes()[static_cast<std::size_t>(cachedElement)];
    juce::ColourGradient centerTint(juce::Colour(theme.glowArgb).withAlpha(0.18f),
                                    bounds.getCentreX(), 262.0f,
                                    juce::Colours::transparentBlack,
                                    bounds.getCentreX() + 260.0f, 262.0f, true);
    g.setGradientFill(centerTint);
    g.fillRect(bounds);

    // 2. Top 長輩圖 3D Embossed Title & Auspicious Greeting Ribbon
    drawChineseSealStamp(g, { 42.0f, 28.0f, 44.0f, 64.0f }, juce::String::fromUTF8("開\n運"));
    drawChineseSealStamp(g, { bounds.getWidth() - 86.0f, 28.0f, 44.0f, 64.0f }, juce::String::fromUTF8("大\n吉"));

    wuxing::drawElderMemeText(g,
                              juce::String::fromUTF8("五行效果器  WU-XING FX"),
                              { 100.0f, 18.0f, bounds.getWidth() - 200.0f, 52.0f },
                              wuxing::makeCjkFont(42.0f, true),
                              juce::Colour(0xFFFFFBCC),
                              juce::Colour(0xFFFFAE19),
                              juce::Colour(0xFF9C110A),
                              3.2f);

    // Greeting pill banner
    const auto ribbon = juce::Rectangle<float>(168.0f, 74.0f, bounds.getWidth() - 336.0f, 28.0f);
    g.setColour(juce::Colour(0xD88F110B));
    g.fillRoundedRectangle(ribbon, 14.0f);
    g.setColour(juce::Colour(0xFFFFE27A));
    g.drawRoundedRectangle(ribbon, 14.0f, 1.8f);

    wuxing::drawElderMemeText(g,
                              juce::String::fromUTF8("☀ 早安・平安喜樂・五行調和・彈奏順利 ☀"),
                              ribbon,
                              wuxing::makeCjkFont(16.0f, true),
                              juce::Colour(0xFFFFF8C4),
                              juce::Colour(0xFFFFD147),
                              juce::Colour(0xFF470804),
                              1.2f);

    // 3. Knob Labels (Bilingual Traditional Chinese + English)
    drawKnobPlaque(g, inputGainSlider.getBounds(), juce::String::fromUTF8("輸入增益"), "INPUT GAIN");
    drawKnobPlaque(g, speedSlider.getBounds(),     juce::String::fromUTF8("語速連發"), "SPEED");
    drawKnobPlaque(g, echoSlider.getBounds(),      juce::String::fromUTF8("回音仙氣"), "ECHO");
    drawKnobPlaque(g, dryWetSlider.getBounds(),    juce::String::fromUTF8("乾濕比例"), "DRY / WET");
    drawKnobPlaque(g, outputVolSlider.getBounds(), juce::String::fromUTF8("輸出音量"), "OUTPUT VOL");

    // 4. Mode Switch Panel Frame & Live Pitch/Activity Indicator
    const auto modeBox = juce::Rectangle<float>(326.0f, 412.0f, 168.0f, 128.0f);
    g.setColour(juce::Colour(0xB84A0B07));
    g.fillRoundedRectangle(modeBox, 10.0f);
    g.setColour(juce::Colour(0xFFFFD86B));
    g.drawRoundedRectangle(modeBox, 10.0f, 1.8f);

    wuxing::drawElderMemeText(g,
                              juce::String::fromUTF8("發聲模式 MODE"),
                              modeBox.withHeight(28.0f),
                              wuxing::makeCjkFont(15.0f, true),
                              juce::Colour(0xFFFFF6B8), juce::Colour(0xFFFFC135),
                              juce::Colour(0xFF3E0603), 1.2f);

    // Live Jewel LED above Bypass Footswitch
    const bool active = !cachedBypass;
    const bool talking = processor.uiGateOpen.load(std::memory_order_relaxed);
    const auto ledCenter = juce::Point<float>(566.0f, 438.0f);
    const float ledR = 11.0f;

    if (active)
    {
        g.setColour((talking ? juce::Colour(0xFFFFF066) : juce::Colour(0xFFFF3A1E)).withAlpha(0.55f));
        g.fillEllipse(ledCenter.x - ledR * 1.7f, ledCenter.y - ledR * 1.7f, ledR * 3.4f, ledR * 3.4f);
    }
    g.setColour(active ? (talking ? juce::Colour(0xFFFFEE58) : juce::Colour(0xFFFF3D1F))
                       : juce::Colour(0xFF3A1D19));
    g.fillEllipse(ledCenter.x - ledR, ledCenter.y - ledR, ledR * 2.0f, ledR * 2.0f);
    g.setColour(juce::Colour(0xFFFFE58A));
    g.drawEllipse(ledCenter.x - ledR, ledCenter.y - ledR, ledR * 2.0f, ledR * 2.0f, 2.0f);

    // 5. Footer Dynamic 長輩圖 Blessing Banner (changes with 金木水火土!)
    const auto footer = juce::Rectangle<float>(166.0f, 558.0f, bounds.getWidth() - 332.0f, 36.0f);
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
                              wuxing::makeCjkFont(18.0f, true),
                              juce::Colour(0xFFFFFFFF),
                              juce::Colour(theme.glowArgb),
                              juce::Colour(0xFF3D0603),
                              1.6f);
}
