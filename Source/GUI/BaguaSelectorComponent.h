#pragma once

#include "FengShuiLookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>
#include <functional>

namespace wuxing
{

// Authentic 五行相生相剋 (Generating & Overcoming Cycle) 5-Way Rotary Selector
// Layout: 木 (top), 火 (upper-left), 土 (lower-left), 金 (lower-right), 水 (upper-right)
// Outer curved 生 arrows (counter-clockwise) + Inner star 剋 arrows + Tactile Feng Shui Rotary Knob in center
class BaguaSelectorComponent : public juce::Component
{
public:
    std::function<void(int)> onElementSelected;

    void setSelectedElement(int idx)
    {
        const int clamped = juce::jlimit(0, 4, idx);
        if (selectedIndex != clamped)
        {
            selectedIndex = clamped;
            repaint();
        }
    }

    int getSelectedElement() const { return selectedIndex; }

    void setLiveTelemetry(float level, float phase, bool open, int activeEl, int orderMode)
    {
        liveLevel = level;
        livePhase = phase;
        gateOpen = open;
        liveActiveElement = juce::jlimit(0, 4, activeEl);
        wordOrderMode = juce::jlimit(0, 2, orderMode);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced(4.0f);
        const auto centre = bounds.getCentre();
        const float R = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto& themes = getElementThemes();
        const int displayIdx = (wordOrderMode == 0) ? selectedIndex : liveActiveElement;
        const auto& activeTheme = themes[static_cast<std::size_t>(displayIdx)];

        // 1. Radiant Feng Shui element aura behind the Luopan
        const float pulse = gateOpen ? (0.45f + 0.35f * liveLevel) : 0.28f;
        juce::ColourGradient aura(juce::Colour(activeTheme.glowArgb).withAlpha(pulse), centre.x, centre.y,
                                  juce::Colour(activeTheme.primaryArgb).withAlpha(0.0f), centre.x + R, centre.y, true);
        g.setGradientFill(aura);
        g.fillEllipse(centre.x - R, centre.y - R, R * 2.0f, R * 2.0f);

        // 2. Dark lacquer Feng Shui Luopan plate with ornate gold rim & subtle 8 Bagua trigrams
        const float plateR = R * 0.96f;
        g.setColour(juce::Colours::black.withAlpha(0.46f));
        g.fillEllipse(centre.x - plateR + 3.0f, centre.y - plateR + 5.0f, plateR * 2.0f, plateR * 2.0f);

        juce::ColourGradient plateGrad(juce::Colour(0xFF54140B), centre.x, centre.y - plateR,
                                       juce::Colour(0xFF1E0503), centre.x, centre.y + plateR, false);
        g.setGradientFill(plateGrad);
        g.fillEllipse(centre.x - plateR, centre.y - plateR, plateR * 2.0f, plateR * 2.0f);

        g.setColour(juce::Colour(0xFFFFD86B));
        g.drawEllipse(centre.x - plateR, centre.y - plateR, plateR * 2.0f, plateR * 2.0f, 3.0f);
        g.setColour(juce::Colour(0xFFB37A1E).withAlpha(0.75f));
        g.drawEllipse(centre.x - plateR * 0.88f, centre.y - plateR * 0.88f, plateR * 1.76f, plateR * 1.76f, 1.2f);

        // Subtle Bagua trigrams around outer rim
        static constexpr int kTrigrams[8] = { 0b111, 0b011, 0b101, 0b001, 0b110, 0b010, 0b100, 0b000 };
        const float triRadius = plateR * 0.93f;
        for (int i = 0; i < 8; ++i)
        {
            const float a = -juce::MathConstants<float>::halfPi + juce::MathConstants<float>::twoPi * static_cast<float>(i) / 8.0f;
            juce::Graphics::ScopedSaveState state(g);
            g.addTransform(juce::AffineTransform::rotation(a + juce::MathConstants<float>::halfPi, centre.x, centre.y));
            const float yBase = centre.y - triRadius;
            const float barW = plateR * 0.115f;
            const float barH = 1.8f;
            g.setColour(juce::Colour(0xFFF3CA62).withAlpha(0.55f));
            for (int line = 0; line < 3; ++line)
            {
                const float ly = yBase + (static_cast<float>(line) - 1.0f) * 3.4f;
                if (((kTrigrams[i] >> line) & 1) != 0)
                    g.fillRect(centre.x - barW * 0.5f, ly, barW, barH);
                else
                {
                    const float segW = barW * 0.42f;
                    g.fillRect(centre.x - barW * 0.5f, ly, segW, barH);
                    g.fillRect(centre.x + barW * 0.5f - segW, ly, segW, barH);
                }
            }
        }

        const float ringR = plateR * 0.65f;
        const float medR  = plateR * 0.195f;

        // Generating cycle order (counter-clockwise on screen): 木(1) -> 火(3) -> 土(4) -> 金(0) -> 水(2) -> 木(1)
        static constexpr std::array<int, 5> kShengCycle = { 1, 3, 4, 0, 2 };

        // 3. Outer Curved Generating Cycle Arrows (相生: 木->火->土->金->水->木)
        for (int s = 0; s < 5; ++s)
        {
            const int fromEl = kShengCycle[static_cast<std::size_t>(s)];
            const int toEl   = kShengCycle[static_cast<std::size_t>((s + 1) % 5)];
            const float aStart = getElementAngle(fromEl);
            const float aEnd   = aStart - juce::MathConstants<float>::twoPi / 5.0f; // -72 deg CCW
            const float padAngle = 0.34f;
            const float arcFrom = aStart - padAngle;
            const float arcTo   = aEnd + padAngle + 0.06f;

            const bool highlight = (fromEl == selectedIndex || toEl == selectedIndex);

            juce::Path arc;
            const int segs = 16;
            for (int k = 0; k <= segs; ++k)
            {
                const float frac = static_cast<float>(k) / static_cast<float>(segs);
                const float ang = arcFrom + (arcTo - arcFrom) * frac;
                const float px = centre.x + std::cos(ang) * ringR;
                const float py = centre.y + std::sin(ang) * ringR;
                if (k == 0) arc.startNewSubPath(px, py);
                else        arc.lineTo(px, py);
            }

            g.setColour(highlight ? juce::Colour(0xFFFFE57F) : juce::Colour(0xFFC9983A).withAlpha(0.72f));
            g.strokePath(arc, juce::PathStrokeType(highlight ? 4.2f : 3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

            // Arrowhead at arcTo pointing counter-clockwise (tangent angle = arcTo - pi/2)
            const juce::Point<float> tip(centre.x + std::cos(arcTo - 0.06f) * ringR,
                                         centre.y + std::sin(arcTo - 0.06f) * ringR);
            const float tang = arcTo - juce::MathConstants<float>::halfPi;
            drawArrowHead(g, tip, tang, highlight ? 8.5f : 7.0f,
                          highlight ? juce::Colour(0xFFFFE57F) : juce::Colour(0xFFC9983A));

            // Embossed 「生」 label just outside the midpoint of each curved arrow
            const float midA = 0.5f * (aStart + aEnd);
            const float lblR = ringR + 15.5f;
            const float lx = centre.x + std::cos(midA) * lblR;
            const float ly = centre.y + std::sin(midA) * lblR;
            drawElderMemeText(g, juce::String::fromUTF8("生"),
                              { lx - 10.0f, ly - 10.0f, 20.0f, 20.0f },
                              makeCjkFont(13.0f, true),
                              juce::Colour(0xFFFFF8C8), juce::Colour(0xFFFFC947),
                              juce::Colour(0xFF470804), 1.1f);
        }

        // 4. Inner Star Overcoming Cycle Arrows (相剋: 木->土->水->火->金->木)
        static constexpr std::array<std::pair<int, int>, 5> kKePairs = {{
            { 1, 4 }, // 木 剋 土
            { 4, 2 }, // 土 剋 水
            { 2, 3 }, // 水 剋 火
            { 3, 0 }, // 火 剋 金
            { 0, 1 }  // 金 剋 木
        }};

        for (const auto& pair : kKePairs)
        {
            const auto pFrom = getMedallionCenter(centre, ringR, pair.first);
            const auto pTo   = getMedallionCenter(centre, ringR, pair.second);
            auto dir = pTo - pFrom;
            const float len = std::max(1.0f, dir.getDistanceFromOrigin());
            dir /= len;

            const auto startPt = pFrom + dir * (medR + 4.0f);
            const auto endPt   = pTo   - dir * (medR + 7.0f);
            const bool activeKe = (pair.first == selectedIndex);

            g.setColour(activeKe ? juce::Colour(0xFFFF6E40).withAlpha(0.92f)
                                 : juce::Colour(0xFFE0B45A).withAlpha(0.45f));
            g.drawLine(startPt.x, startPt.y, endPt.x, endPt.y, activeKe ? 2.2f : 1.5f);

            const float angle = std::atan2(dir.y, dir.x);
            drawArrowHead(g, endPt + dir * 3.0f, angle, activeKe ? 7.2f : 5.8f,
                          activeKe ? juce::Colour(0xFFFF6E40) : juce::Colour(0xFFE0B45A).withAlpha(0.75f));

            // Small 「剋」 glyph near the origin of each star line
            const auto kePos = pFrom + dir * (medR + 14.0f) + juce::Point<float>(-dir.y, dir.x) * 8.5f;
            g.setFont(makeCjkFont(11.0f, true));
            g.setColour(activeKe ? juce::Colour(0xFFFFD180) : juce::Colour(0xFFE8C882).withAlpha(0.75f));
            g.drawText(juce::String::fromUTF8("剋"),
                       juce::Rectangle<float>(kePos.x - 8.0f, kePos.y - 8.0f, 16.0f, 16.0f),
                       juce::Justification::centred, false);
        }

        // 5. Five Element Medallions (木 top, 火 upper-left, 土 lower-left, 金 lower-right, 水 upper-right)
        for (int i = 0; i < 5; ++i)
        {
            const auto pos = getMedallionCenter(centre, ringR, i);
            const bool active = (i == displayIdx);
            const auto& th = themes[static_cast<std::size_t>(i)];

            if (active)
            {
                g.setColour(juce::Colour(th.glowArgb).withAlpha(0.65f));
                g.fillEllipse(pos.x - medR - 5.0f, pos.y - medR - 5.0f, (medR + 5.0f) * 2.0f, (medR + 5.0f) * 2.0f);
            }

            // Classic 五行 lacquer medallion (金 gets gleaming silver-gold sheen!)
            juce::Colour baseCol = (i == 0) ? juce::Colour(0xFFD6D8DE) : juce::Colour(th.primaryArgb);
            juce::ColourGradient medGrad(active ? baseCol.brighter(0.35f) : baseCol.darker(0.35f),
                                         pos.x, pos.y - medR,
                                         active ? baseCol.darker(0.18f) : baseCol.darker(0.68f),
                                         pos.x, pos.y + medR, false);
            g.setGradientFill(medGrad);
            g.fillEllipse(pos.x - medR, pos.y - medR, medR * 2.0f, medR * 2.0f);

            g.setColour(active ? juce::Colour(0xFFFFF9C4) : juce::Colour(0xFFC9983A));
            g.drawEllipse(pos.x - medR, pos.y - medR, medR * 2.0f, medR * 2.0f, active ? 3.0f : 1.6f);

            const auto kanjiRect = juce::Rectangle<float>(pos.x - medR, pos.y - medR * 0.88f, medR * 2.0f, medR * 1.24f);
            drawElderMemeText(g,
                              juce::String::fromUTF8(th.kanji),
                              kanjiRect,
                              makeCjkFont(medR * 1.08f, true),
                              active ? juce::Colour(0xFFFFFFFF) : juce::Colour(0xFFFFEAB0),
                              active ? juce::Colour(0xFFFFDE59) : juce::Colour(0xFFC99D3B),
                              juce::Colour(0xFF3E0803),
                              active ? 1.8f : 1.2f);

            g.setFont(juce::Font(juce::FontOptions(medR * 0.42f, juce::Font::bold)));
            g.setColour(active ? (i == 0 ? juce::Colour(0xFF2B1206) : juce::Colours::white)
                               : juce::Colour(0xFFFAE5B5));
            g.drawText(th.jyutping,
                       juce::Rectangle<float>(pos.x - medR, pos.y + medR * 0.24f, medR * 2.0f, medR * 0.60f),
                       juce::Justification::centred, false);
        }

        // 6. CENTRAL 5-POSITION FENG SHUI ROTARY KNOB right in the middle of the pentagram!
        const float knobR = plateR * 0.255f;
        const float targetAngle = getElementAngle(selectedIndex);

        // Detent tick marks around center rotary collar
        for (int i = 0; i < 5; ++i)
        {
            const float a = getElementAngle(i);
            const float r1 = knobR + 3.0f;
            const float r2 = knobR + 8.5f;
            const bool isSel = (i == displayIdx);
            g.setColour(isSel ? juce::Colour(0xFFFFF176) : juce::Colour(0xFFC9983A).withAlpha(0.7f));
            g.drawLine(centre.x + std::cos(a) * r1, centre.y + std::sin(a) * r1,
                       centre.x + std::cos(a) * r2, centre.y + std::sin(a) * r2,
                       isSel ? 3.0f : 1.6f);
        }

        // Knob shadow
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillEllipse(centre.x - knobR + 2.0f, centre.y - knobR + 4.0f, knobR * 2.0f, knobR * 2.0f);

        // Imperial Brass Feng Shui Rotary Knob body
        juce::ColourGradient knobGrad(juce::Colour(0xFFFFF5B0), centre.x - knobR, centre.y - knobR,
                                      juce::Colour(0xFF7D4B09), centre.x + knobR, centre.y + knobR, false);
        knobGrad.addColour(0.48, juce::Colour(0xFFDDA536));
        g.setGradientFill(knobGrad);
        g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);
        g.setColour(juce::Colour(0xFF4D2103));
        g.drawEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f, 2.0f);

        // Inner crimson-lacquer cap (pulses gently when guitar triggers voice!)
        const float capR = knobR * 0.74f;
        juce::ColourGradient capGrad(gateOpen ? juce::Colour(activeTheme.primaryArgb).brighter(0.25f) : juce::Colour(0xFF7D1B0E),
                                     centre.x, centre.y - capR,
                                     juce::Colour(0xFF2E0704), centre.x, centre.y + capR, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colour(0xFFFFE58A));
        g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.5f);

        // Rotating sculpted pointer arrow on the central rotary knob pointing to active element!
        {
            juce::Graphics::ScopedSaveState state(g);
            g.addTransform(juce::AffineTransform::rotation(targetAngle + juce::MathConstants<float>::halfPi, centre.x, centre.y));

            juce::Path pointer;
            pointer.startNewSubPath(centre.x, centre.y - knobR - 4.0f);
            pointer.lineTo(centre.x - 6.5f, centre.y - knobR * 0.35f);
            pointer.lineTo(centre.x + 6.5f, centre.y - knobR * 0.35f);
            pointer.closeSubPath();

            g.setColour(juce::Colour(0xFFFF2D16));
            g.fillPath(pointer);
            g.setColour(juce::Colour(0xFFFFF5B8));
            g.strokePath(pointer, juce::PathStrokeType(1.3f));
        }

        // Center 「五行」 calligraphy embossed on the rotary cap
        drawElderMemeText(g,
                          juce::String::fromUTF8("五行"),
                          juce::Rectangle<float>(centre.x - capR, centre.y - capR * 0.65f, capR * 2.0f, capR * 1.3f),
                          makeCjkFont(capR * 0.78f, true),
                          juce::Colour(0xFFFFFACC),
                          juce::Colour(0xFFFFC93B),
                          juce::Colour(0xFF470804),
                          1.3f);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced(4.0f);
        const auto centre = bounds.getCentre();
        const float R = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float plateR = R * 0.96f;
        const float knobR = plateR * 0.28f;

        dragStartY = e.position.y;
        dragStartCyclePos = elementToCyclePos(selectedIndex);

        if (e.position.getDistanceFrom(centre) <= knobR)
        {
            draggingCenterKnob = true;
            return;
        }

        draggingCenterKnob = false;
        selectNearestToPoint(e.position, centre, plateR * 0.65f);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced(4.0f);
        const auto centre = bounds.getCentre();
        if (draggingCenterKnob)
        {
            // Dragging vertically OR radially around the rotary knob snaps between the 5 detents!
            if (e.position.getDistanceFrom(centre) > 22.0f)
            {
                selectNearestToPoint(e.position, centre, bounds.getWidth() * 0.32f);
            }
            else
            {
                const int deltaSteps = static_cast<int>(std::lround((dragStartY - e.position.y) / 26.0f));
                const int nextCycle = ((dragStartCyclePos + deltaSteps) % 5 + 5) % 5;
                selectIndex(cyclePosToElement(nextCycle));
            }
        }
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (draggingCenterKnob && e.getDistanceFromDragStart() < 5.0f)
        {
            // Quick click on central rotary knob steps cleanly to the next 五行 element along 生!
            const int nextCycle = (elementToCyclePos(selectedIndex) + 1) % 5;
            selectIndex(cyclePosToElement(nextCycle));
        }
        draggingCenterKnob = false;
    }

    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        if (std::abs(wheel.deltaY) > 0.01f)
        {
            const int dir = (wheel.deltaY > 0.0f) ? 1 : -1;
            const int nextCycle = ((elementToCyclePos(selectedIndex) + dir) % 5 + 5) % 5;
            selectIndex(cyclePosToElement(nextCycle));
        }
    }

private:
    static void drawArrowHead(juce::Graphics& g, juce::Point<float> tip, float angleRad, float size, juce::Colour col)
    {
        juce::Path head;
        head.startNewSubPath(tip);
        head.lineTo(tip.x - std::cos(angleRad - 0.45f) * size, tip.y - std::sin(angleRad - 0.45f) * size);
        head.lineTo(tip.x - std::cos(angleRad + 0.45f) * size, tip.y - std::sin(angleRad + 0.45f) * size);
        head.closeSubPath();
        g.setColour(col);
        g.fillPath(head);
    }

    // Authentic 五行相生 visual angles:
    // 木(1): -90° (Top), 火(3): -162° (Upper-Left), 土(4): +126° (Lower-Left), 金(0): +54° (Lower-Right), 水(2): -18° (Upper-Right)
    static float getElementAngle(int elIdx)
    {
        constexpr float deg2rad = juce::MathConstants<float>::pi / 180.0f;
        switch (elIdx)
        {
            case 1: return  -90.0f * deg2rad; // 木
            case 3: return -162.0f * deg2rad; // 火
            case 4: return  126.0f * deg2rad; // 土
            case 0: return   54.0f * deg2rad; // 金
            case 2: return  -18.0f * deg2rad; // 水
            default: return -90.0f * deg2rad;
        }
    }

    static int elementToCyclePos(int elIdx)
    {
        static constexpr std::array<int, 5> map = { 3, 0, 4, 1, 2 }; // 金=3, 木=0, 水=4, 火=1, 土=2
        return map[static_cast<std::size_t>(juce::jlimit(0, 4, elIdx))];
    }

    static int cyclePosToElement(int pos)
    {
        static constexpr std::array<int, 5> rev = { 1, 3, 4, 0, 2 }; // 木, 火, 土, 金, 水
        return rev[static_cast<std::size_t>(juce::jlimit(0, 4, pos))];
    }

    static juce::Point<float> getMedallionCenter(juce::Point<float> centre, float ringR, int idx)
    {
        const float a = getElementAngle(idx);
        return { centre.x + std::cos(a) * ringR, centre.y + std::sin(a) * ringR };
    }

    void selectNearestToPoint(juce::Point<float> pt, juce::Point<float> centre, float ringR)
    {
        int closest = selectedIndex;
        float bestDist = 1.0e9f;
        for (int i = 0; i < 5; ++i)
        {
            const float d = pt.getDistanceFrom(getMedallionCenter(centre, ringR, i));
            if (d < bestDist)
            {
                bestDist = d;
                closest = i;
            }
        }
        selectIndex(closest);
    }

    void selectIndex(int idx)
    {
        const int clamped = juce::jlimit(0, 4, idx);
        if (clamped != selectedIndex)
        {
            selectedIndex = clamped;
            repaint();
            if (onElementSelected)
                onElementSelected(selectedIndex);
        }
    }

    int selectedIndex = 0;
    int liveActiveElement = 0;
    int wordOrderMode = 0;
    float liveLevel = 0.0f;
    float livePhase = 0.0f;
    bool gateOpen = false;
    bool draggingCenterKnob = false;
    float dragStartY = 0.0f;
    int dragStartCyclePos = 0;
};

} // namespace wuxing
