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
    juce::uint32 primaryArgb;
    juce::uint32 glowArgb;
};

inline const std::array<ElementTheme, 5>& getElementThemes()
{
    static const std::array<ElementTheme, 5> themes = {{
        { "金", "gam1",  "METAL", "金玉滿堂・財源廣進・認同請分享", 0xFFD4AF37, 0xFFFFF099 },
        { "木", "muk6",  "WOOD",  "生機勃勃・步步高升・平安喜樂",   0xFF1F9D55, 0xFF7CF2A8 },
        { "水", "seoi2", "WATER", "風生水起・如魚得水・萬事如意",   0xFF1B84D6, 0xFF7CE0FF },
        { "火", "fo2",   "FIRE",  "紅紅火火・大紅大紫・夾Band大吉", 0xFFD9381E, 0xFFFF9A5C },
        { "土", "tou2",  "EARTH", "穩如泰山・厚德載物・健康長壽",   0xFFB87324, 0xFFFFD27D }
    }};
    return themes;
}

inline juce::String pickBestCjkFontName()
{
    static const juce::String cached = []() -> juce::String
    {
        const auto available = juce::Font::findAllTypefaceNames();
        const char* preferred[] = {
            "BiauKai",           // macOS Traditional Chinese Kai calligraphy (peak 長輩圖!)
            "Kaiti TC",          // macOS Traditional Chinese Kai
            "DFKai-SB",          // Windows Traditional Chinese 標楷體 (ultimate 長輩圖!)
            "Songti TC",         // macOS Song serif
            "PingFang TC",       // macOS modern TC
            "Microsoft JhengHei",// Windows 正黑體
            "PMingLiU",          // Windows 新細明體
            "Noto Serif CJK TC", // Linux CJK Serif
            "Noto Sans CJK TC",  // Linux CJK Sans
            "Noto Sans CJK HK",
            "Noto Serif CJK HK"
        };
        for (const char* name : preferred)
        {
            if (available.contains(name))
                return juce::String(name);
        }
        for (const auto& f : available)
        {
            if (f.containsIgnoreCase("CJK") || f.containsIgnoreCase("Kai")
                || f.containsIgnoreCase("PingFang") || f.containsIgnoreCase("JhengHei"))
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

// Draws authentic 長輩圖 3D outlined gold-gradient Chinese text!
inline void drawElderMemeText(juce::Graphics& g,
                              const juce::String& text,
                              juce::Rectangle<float> area,
                              const juce::Font& font,
                              juce::Colour topGold,
                              juce::Colour bottomGold,
                              juce::Colour outlineColour,
                              float outlinePx = 2.5f,
                              juce::Justification just = juce::Justification::centred)
{
    g.setFont(font);

    // Soft dark drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawText(text, area.translated(2.0f, 3.0f), just, false);

    // Thick crimson/maroon outline (classic 長輩圖 stroke!)
    g.setColour(outlineColour);
    const int steps = 8;
    for (int i = 0; i < steps; ++i)
    {
        const float angle = juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(steps);
        const float dx = std::cos(angle) * outlinePx;
        const float dy = std::sin(angle) * outlinePx;
        g.drawText(text, area.translated(dx, dy), just, false);
    }

    // Metallic gold gradient fill
    juce::ColourGradient grad(topGold, area.getX(), area.getY(),
                              bottomGold, area.getX(), area.getBottom(), false);
    grad.addColour(0.45, juce::Colour(0xFFFFF8C4));
    g.setGradientFill(grad);
    g.drawText(text, area, just, false);
}

// Custom Feng Shui Brass Coin (古銅錢) Knob & Stompbox LookAndFeel
class FengShuiLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FengShuiLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFFFF4C8));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xB84A0E0E));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xFFE0B44C));
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& /*slider*/) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(5.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Outer luminous value arc
        const float arcR = radius + 2.5f;
        juce::Path bgArc;
        bgArc.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0x993B1406));
        g.strokePath(bgArc, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valArc;
        valArc.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(juce::Colour(0xFFFFE47A));
        g.strokePath(valArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Drop shadow under coin knob
        g.setColour(juce::Colours::black.withAlpha(0.48f));
        g.fillEllipse(centre.x - radius + 2.0f, centre.y - radius + 4.0f, radius * 2.0f, radius * 2.0f);

        // Outer beveled imperial gold coin ring
        juce::ColourGradient outerGrad(juce::Colour(0xFFFFF2A6), centre.x - radius, centre.y - radius,
                                       juce::Colour(0xFF8C5B12), centre.x + radius, centre.y + radius, false);
        outerGrad.addColour(0.5, juce::Colour(0xFFD9A136));
        g.setGradientFill(outerGrad);
        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colour(0xFF5A2B04));
        g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.8f);

        // Inner recessed antique bronze/jade face
        const float innerR = radius * 0.78f;
        juce::ColourGradient innerGrad(juce::Colour(0xFF7B2111), centre.x, centre.y - innerR,
                                       juce::Colour(0xFF3E0B05), centre.x, centre.y + innerR, false);
        g.setGradientFill(innerGrad);
        g.fillEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
        g.setColour(juce::Colour(0xFFF5D06A));
        g.drawEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.4f);

        // Rotating Feng Shui coin square motif in center
        {
            juce::Graphics::ScopedSaveState state(g);
            g.addTransform(juce::AffineTransform::rotation(angle, centre.x, centre.y));
            const float sq = radius * 0.34f;
            juce::Rectangle<float> squareRect(centre.x - sq * 0.5f, centre.y - sq * 0.5f, sq, sq);
            g.setColour(juce::Colour(0xFF260804));
            g.fillRect(squareRect);
            g.setColour(juce::Colour(0xFFFFD86B));
            g.drawRect(squareRect, 1.6f);

            // Bright red-gold pointer jewel pointing to 12 o'clock before rotation
            juce::Path ptr;
            ptr.addRoundedRectangle(centre.x - 2.6f, centre.y - radius * 0.88f, 5.2f, radius * 0.44f, 2.2f);
            g.setColour(juce::Colour(0xFFFF3A1E));
            g.fillPath(ptr);
            g.setColour(juce::Colour(0xFFFFF6B8));
            g.strokePath(ptr, juce::PathStrokeType(1.1f));
        }
    }
};

} // namespace wuxing
