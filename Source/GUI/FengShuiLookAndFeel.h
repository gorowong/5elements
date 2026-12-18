#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace wuxing
{

struct ElementTheme
{
    const char* kanji;
    const char* jyutping;
    const char* english;
    const char* blessing;
    juce::uint32 inkArgb;
    juce::uint32 washArgb;
    juce::uint32 accentArgb;
};

inline const std::array<ElementTheme, 5>& getElementThemes()
{
    static const std::array<ElementTheme, 5> themes = {{
        { "金", "gam1",  "METAL", "金玉滿堂・古法煉音・萬事如意", 0xFF5C5850, 0x56827C70, 0xFFA62B1C },
        { "木", "muk6",  "WOOD",  "生機勃勃・步步高升・平安喜樂", 0xFF255434, 0x422A683A, 0xFF2B6B3E },
        { "水", "seoi2", "WATER", "風生水起・如魚得水・川流不息", 0xFF1E4B6E, 0x42225880, 0xFF235C88 },
        { "火", "fo2",   "FIRE",  "紅紅火火・大紅大紫・夾Band大吉", 0xFF9C2216, 0x48A82416, 0xFFB02819 },
        { "土", "tou2",  "EARTH", "穩如泰山・厚德載物・根深葉茂", 0xFF7A5415, 0x4896681C, 0xFF996A1C }
    }};
    return themes;
}

inline juce::String pickBestCjkFontName()
{
    static const juce::String cached = []() -> juce::String
    {
        const auto available = juce::Font::findAllTypefaceNames();
        const char* preferred[] = {
            "BiauKai",           // macOS Traditional Chinese Kai calligraphy
            "Kaiti TC",
            "DFKai-SB",          // Windows 標楷體
            "Songti TC",         // macOS Song woodblock serif
            "PMingLiU",          // Windows Ming woodblock serif
            "PingFang TC",
            "Microsoft JhengHei",
            "Noto Serif CJK TC",
            "Noto Sans CJK TC",
            "Noto Serif CJK HK",
            "Noto Sans CJK HK"
        };
        for (const char* name : preferred)
        {
            if (available.contains(name))
                return juce::String(name);
        }
        for (const auto& f : available)
        {
            if (f.containsIgnoreCase("CJK") || f.containsIgnoreCase("Kai")
                || f.containsIgnoreCase("Song") || f.containsIgnoreCase("Ming"))
                return f;
        }
        return juce::Font::getDefaultSerifFontName();
    }();
    return cached;
}

inline juce::Font makeCjkFont(float height, bool bold = true)
{
    auto opts = juce::FontOptions(pickBestCjkFontName(), height,
                                  bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font(opts);
}

// Draws weathered woodblock Sumi-e ink calligraphy with subtle warm parchment paper highlight
inline void drawWoodblockText(juce::Graphics& g,
                              const juce::String& text,
                              juce::Rectangle<float> area,
                              const juce::Font& font,
                              juce::Colour inkColour = juce::Colour(0xFF21150C),
                              juce::Justification just = juce::Justification::centred)
{
    g.setFont(font);
    g.setColour(juce::Colour(0x55F6E8CC));
    g.drawText(text, area.translated(0.0f, 1.0f), just, false);
    g.setColour(inkColour);
    g.drawText(text, area, just, false);
}

// Custom slider that opens its inline value text editor when the user double-clicks the knob itself!
class ChickenKnobSlider : public juce::Slider
{
public:
    ChickenKnobSlider()
    {
        setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        setDoubleClickReturnValue(false, 0.0);
        setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                            juce::MathConstants<float>::pi * 2.75f,
                            true);
    }

    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        showTextBox();
    }
};

// Ancient Chinese Scripture (古籍經書) LookAndFeel with Vintage Bakelite Guitar Chicken-Head Knobs
class FengShuiLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FengShuiLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFF3E4C6));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xD622160E));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xB8B6935E));
        setColour(juce::Slider::textBoxHighlightColourId, juce::Colour(0xFF9C2116));
        setColour(juce::TextEditor::textColourId, juce::Colour(0xFFFFF3D6));
        setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF1C110A));
        setColour(juce::TextEditor::outlineColourId, juce::Colour(0xFFD99D43));
        setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xFFE5B45B));
    }

    // Sculpted vintage Bakelite guitar chicken-head pointer knob (pointing UP at angle 0)
    static void drawChickenHeadKnob(juce::Graphics& g,
                                    juce::Point<float> centre,
                                    float radius,
                                    float angleRad,
                                    bool redTipAccent = false)
    {
        // Build sculpted chicken-head silhouette in local space around (0, 0)
        auto makeBodyPath = [radius]() -> juce::Path
        {
            const float tipY = -radius * 1.04f;
            const float skirtR = radius * 0.62f;
            juce::Path p;
            p.startNewSubPath(0.0f, tipY);
            p.cubicTo(radius * 0.14f, tipY,
                      radius * 0.25f, -radius * 0.56f,
                      radius * 0.34f, -radius * 0.24f);
            p.cubicTo(skirtR * 0.92f, -skirtR * 0.16f,
                      skirtR, skirtR * 0.10f,
                      skirtR, skirtR * 0.34f);
            p.cubicTo(skirtR, skirtR * 0.92f,
                      skirtR * 0.52f, skirtR * 1.18f,
                      0.0f, skirtR * 1.18f);
            p.cubicTo(-skirtR * 0.52f, skirtR * 1.18f,
                      -skirtR, skirtR * 0.92f,
                      -skirtR, skirtR * 0.34f);
            p.cubicTo(-skirtR, skirtR * 0.10f,
                      -skirtR * 0.92f, -skirtR * 0.16f,
                      -radius * 0.34f, -radius * 0.24f);
            p.cubicTo(-radius * 0.25f, -radius * 0.56f,
                      -radius * 0.14f, tipY,
                      0.0f, tipY);
            p.closeSubPath();
            return p;
        };

        const juce::Path body = makeBodyPath();

        // Soft cast ground shadow
        {
            juce::Graphics::ScopedSaveState s(g);
            g.addTransform(juce::AffineTransform::rotation(angleRad)
                               .translated(centre.x + 2.2f, centre.y + 3.4f));
            g.setColour(juce::Colour(0x6E120803));
            g.fillPath(body);
        }

        // Main rotated Bakelite chicken-head body
        {
            juce::Graphics::ScopedSaveState s(g);
            g.addTransform(juce::AffineTransform::rotation(angleRad)
                               .translated(centre.x, centre.y));

            juce::ColourGradient grad(juce::Colour(0xFF522C1F), -radius * 0.5f, -radius,
                                      juce::Colour(0xFF100604),  radius * 0.6f,  radius * 0.8f, false);
            grad.addColour(0.45, juce::Colour(0xFF28120C));
            g.setGradientFill(grad);
            g.fillPath(body);

            g.setColour(juce::Colour(0xFF0E0503));
            g.strokePath(body, juce::PathStrokeType(1.4f));

            // Specular Bakelite highlight ridge along left side of nose
            juce::Path bevel;
            bevel.startNewSubPath(-radius * 0.05f, -radius * 0.94f);
            bevel.quadraticTo(-radius * 0.22f, -radius * 0.42f, -radius * 0.36f, -radius * 0.12f);
            g.setColour(juce::Colour(0x48F5DEBA));
            g.strokePath(bevel, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Cream-ivory inlaid pointer stripe down the tapered beak
            g.setColour(juce::Colour(0xFFF5E7CA));
            g.drawLine(0.0f, -radius * 0.94f, 0.0f, -radius * 0.10f, std::max(2.6f, radius * 0.095f));
            if (redTipAccent)
            {
                g.setColour(juce::Colour(0xFFC83020));
                g.drawLine(0.0f, -radius * 0.94f, 0.0f, -radius * 0.56f, std::max(1.8f, radius * 0.065f));
            }

            // Recessed antique brass center slotted screw cap
            const float capR = radius * 0.24f;
            const float capY = radius * 0.10f;
            juce::ColourGradient brass(juce::Colour(0xFFF2DFB0), -capR, capY - capR,
                                       juce::Colour(0xFF4E3716),  capR, capY + capR, false);
            brass.addColour(0.6, juce::Colour(0xFF9E7A3D));
            g.setGradientFill(brass);
            g.fillEllipse(-capR, capY - capR, capR * 2.0f, capR * 2.0f);
            g.setColour(juce::Colour(0xFF241208));
            g.drawEllipse(-capR, capY - capR, capR * 2.0f, capR * 2.0f, 1.1f);
            g.setColour(juce::Colour(0xFF3C260E));
            g.drawLine(-capR * 0.55f, capY, capR * 0.55f, capY, 1.2f);
        }
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& /*slider*/) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.45f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // 11 hand-printed woodblock ink radial tick marks around the knob
        for (int i = 0; i <= 10; ++i)
        {
            const float frac = static_cast<float>(i) / 10.0f;
            const float a = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float r1 = radius * 0.92f;
            const float r2 = radius * ((i == 0 || i == 5 || i == 10) ? 1.12f : 1.05f);
            g.setColour(i == 5 ? juce::Colour(0xFF9C2116) : juce::Colour(0xCC2C1C10));
            g.drawLine(centre.x + std::cos(a) * r1, centre.y + std::sin(a) * r1,
                       centre.x + std::cos(a) * r2, centre.y + std::sin(a) * r2,
                       (i == 0 || i == 5 || i == 10) ? 2.0f : 1.3f);
        }

        // Subtle brass bushing ring on the parchment
        const float bushR = radius * 0.66f;
        g.setColour(juce::Colour(0x2E2A180C));
        g.fillEllipse(centre.x - bushR, centre.y - bushR, bushR * 2.0f, bushR * 2.0f);
        g.setColour(juce::Colour(0x784F351E));
        g.drawEllipse(centre.x - bushR, centre.y - bushR, bushR * 2.0f, bushR * 2.0f, 1.1f);

        // Vintage guitar chicken-head pointer knob!
        drawChickenHeadKnob(g, centre, radius * 0.88f, angle, false);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto area = button.getLocalBounds().toFloat().reduced(1.0f);
        auto bg = backgroundColour;
        if (shouldDrawButtonAsDown)
            bg = bg.darker(0.12f);
        else if (shouldDrawButtonAsHighlighted)
            bg = bg.brighter(0.08f);

        g.setColour(bg);
        g.fillRoundedRectangle(area, 3.5f);
        g.setColour(juce::Colour(0xCC301E11));
        g.drawRoundedRectangle(area, 3.5f, 1.4f);
    }
};

} // namespace wuxing
