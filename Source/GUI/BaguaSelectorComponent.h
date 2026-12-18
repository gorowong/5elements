#pragma once

#include "FengShuiLookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>
#include <functional>

namespace wuxing
{

// Authentic Woodblock-Printed 五行相生相剋 Diagram + Central Vintage Guitar Chicken-Head 5-Way Rotary Switch
// Layout: 木 (top), 火 (upper-left), 土 (lower-left), 金 (lower-right), 水 (upper-right)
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

        // 1. Weathered woodblock double outer circle printed directly onto the aged scripture paper
        const float plateR = R * 0.96f;
        g.setColour(juce::Colour(0x24E8D4AE));
        g.fillEllipse(centre.x - plateR, centre.y - plateR, plateR * 2.0f, plateR * 2.0f);

        g.setColour(juce::Colour(0xBA2B1B10));
        g.drawEllipse(centre.x - plateR, centre.y - plateR, plateR * 2.0f, plateR * 2.0f, 2.3f);
        g.setColour(juce::Colour(0x782B1B10));
        g.drawEllipse(centre.x - plateR * 0.95f, centre.y - plateR * 0.95f, plateR * 1.90f, plateR * 1.90f, 1.0f);
        g.setColour(juce::Colour(0x662B1B10));
        g.drawEllipse(centre.x - plateR * 0.84f, centre.y - plateR * 0.84f, plateR * 1.68f, plateR * 1.68f, 1.1f);

        // Faint woodblock Bagua trigrams around outer ring
        static constexpr int kTrigrams[8] = { 0b111, 0b011, 0b101, 0b001, 0b110, 0b010, 0b100, 0b000 };
        const float triRadius = plateR * 0.895f;
        for (int i = 0; i < 8; ++i)
        {
            const float a = -juce::MathConstants<float>::halfPi + juce::MathConstants<float>::twoPi * static_cast<float>(i) / 8.0f;
            juce::Graphics::ScopedSaveState state(g);
            g.addTransform(juce::AffineTransform::rotation(a + juce::MathConstants<float>::halfPi, centre.x, centre.y));
            const float yBase = centre.y - triRadius;
            const float barW = plateR * 0.11f;
            const float barH = 1.9f;
            g.setColour(juce::Colour(0x882B1B10));
            for (int line = 0; line < 3; ++line)
            {
                const float ly = yBase + (static_cast<float>(line) - 1.0f) * 3.5f;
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

        const float ringR = plateR * 0.64f;
        const float medR  = plateR * 0.185f;
        static constexpr std::array<int, 5> kShengCycle = { 1, 3, 4, 0, 2 }; // 木->火->土->金->水->木

        // 2. Outer Curved Generating Cycle Arrows (相生) in Sumi-e ink & cinnabar highlight
        for (int s = 0; s < 5; ++s)
        {
            const int fromEl = kShengCycle[static_cast<std::size_t>(s)];
            const int toEl   = kShengCycle[static_cast<std::size_t>((s + 1) % 5)];
            const float aStart = getElementAngle(fromEl);
            const float aEnd   = aStart - juce::MathConstants<float>::twoPi / 5.0f;
            const float padAngle = 0.34f;
            const float arcFrom = aStart - padAngle;
            const float arcTo   = aEnd + padAngle + 0.06f;
            const bool hi = (fromEl == displayIdx || toEl == displayIdx);

            juce::Path arc;
            constexpr int segs = 16;
            for (int k = 0; k <= segs; ++k)
            {
                const float ang = arcFrom + (arcTo - arcFrom) * (static_cast<float>(k) / static_cast<float>(segs));
                const float px = centre.x + std::cos(ang) * ringR;
                const float py = centre.y + std::sin(ang) * ringR;
                if (k == 0) arc.startNewSubPath(px, py);
                else        arc.lineTo(px, py);
            }

            const auto col = hi ? juce::Colour(0xF09E2116) : juce::Colour(0xB2362314);
            g.setColour(col);
            g.strokePath(arc, juce::PathStrokeType(hi ? 4.4f : 3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

            const juce::Point<float> tip(centre.x + std::cos(arcTo - 0.05f) * ringR,
                                         centre.y + std::sin(arcTo - 0.05f) * ringR);
            drawArrowHead(g, tip, arcTo - juce::MathConstants<float>::halfPi, hi ? 8.8f : 7.5f, col);

            const float midA = 0.5f * (aStart + aEnd);
            const float lblR = ringR + 16.5f;
            const float lx = centre.x + std::cos(midA) * lblR;
            const float ly = centre.y + std::sin(midA) * lblR;
            drawWoodblockText(g, juce::String::fromUTF8("生"),
                              { lx - 10.0f, ly - 10.0f, 20.0f, 20.0f },
                              makeCjkFont(13.5f, true),
                              hi ? juce::Colour(0xFF9E2116) : juce::Colour(0xFF2A180D));
        }

        // 3. Inner Star Overcoming Cycle Arrows (相剋)
        static constexpr std::array<std::pair<int, int>, 5> kKePairs = {{
            { 1, 4 }, { 4, 2 }, { 2, 3 }, { 3, 0 }, { 0, 1 }
        }};

        for (const auto& pair : kKePairs)
        {
            const auto pFrom = getMedallionCenter(centre, ringR, pair.first);
            const auto pTo   = getMedallionCenter(centre, ringR, pair.second);
            auto dir = pTo - pFrom;
            dir /= std::max(1.0f, dir.getDistanceFromOrigin());

            const auto startPt = pFrom + dir * (medR + 4.0f);
            const auto endPt   = pTo   - dir * (medR + 7.5f);
            const bool hi = (pair.first == displayIdx);

            const auto col = hi ? juce::Colour(0xE89E2116) : juce::Colour(0x7A301E12);
            g.setColour(col);
            g.drawLine(startPt.x, startPt.y, endPt.x, endPt.y, hi ? 2.2f : 1.5f);
            drawArrowHead(g, endPt + dir * 3.0f, std::atan2(dir.y, dir.x), hi ? 7.2f : 6.0f, col);

            const auto kePos = pFrom + dir * (medR + 14.5f) + juce::Point<float>(-dir.y, dir.x) * 8.5f;
            g.setFont(makeCjkFont(11.5f, true));
            g.setColour(hi ? juce::Colour(0xFF9E2116) : juce::Colour(0xB8301C0F));
            g.drawText(juce::String::fromUTF8("剋"),
                       juce::Rectangle<float>(kePos.x - 8.0f, kePos.y - 8.0f, 16.0f, 16.0f),
                       juce::Justification::centred, false);
        }

        // 4. Five Mineral-Ink Woodblock Element Medallions (木, 火, 土, 金, 水)
        for (int i = 0; i < 5; ++i)
        {
            const auto pos = getMedallionCenter(centre, ringR, i);
            const bool active = (i == displayIdx);
            const auto& th = themes[static_cast<std::size_t>(i)];

            if (active)
            {
                g.setColour(juce::Colour(0xDD9E2116));
                g.drawEllipse(pos.x - medR - 4.0f, pos.y - medR - 4.0f, (medR + 4.0f) * 2.0f, (medR + 4.0f) * 2.0f, 2.2f);
            }

            g.setColour(active ? juce::Colour(th.inkArgb) : juce::Colour(th.washArgb));
            g.fillEllipse(pos.x - medR, pos.y - medR, medR * 2.0f, medR * 2.0f);

            g.setColour(active ? juce::Colour(0xFF9E1F16) : juce::Colour(th.inkArgb));
            g.drawEllipse(pos.x - medR, pos.y - medR, medR * 2.0f, medR * 2.0f, active ? 2.8f : 2.1f);

            g.setColour(juce::Colour(th.inkArgb).withAlpha(0.45f));
            g.drawEllipse(pos.x - medR + 3.5f, pos.y - medR + 3.5f, (medR - 3.5f) * 2.0f, (medR - 3.5f) * 2.0f, 0.9f);

            const auto kanjiRect = juce::Rectangle<float>(pos.x - medR, pos.y - medR * 0.86f, medR * 2.0f, medR * 1.24f);
            drawWoodblockText(g,
                              juce::String::fromUTF8(th.kanji),
                              kanjiRect,
                              makeCjkFont(medR * 1.12f, true),
                              active ? juce::Colour(0xFFF8EDD4) : juce::Colour(0xFF1F130A));

            g.setFont(juce::Font(juce::FontOptions(medR * 0.40f, juce::Font::bold)));
            g.setColour(active ? juce::Colour(0xFFF0DEC0) : juce::Colour(0xFF3A2414));
            g.drawText(th.jyutping,
                       juce::Rectangle<float>(pos.x - medR, pos.y + medR * 0.25f, medR * 2.0f, medR * 0.58f),
                       juce::Justification::centred, false);
        }

        // 5. Detent ink notches + CENTRAL VINTAGE GUITAR CHICKEN-HEAD 5-WAY ROTARY SWITCH!
        const float knobR = plateR * 0.27f;
        for (int i = 0; i < 5; ++i)
        {
            const float a = getElementAngle(i);
            const float r1 = knobR * 1.02f;
            const float r2 = knobR * 1.24f;
            const bool isSel = (i == displayIdx);
            g.setColour(isSel ? juce::Colour(0xFFA82217) : juce::Colour(0xCC362214));
            g.drawLine(centre.x + std::cos(a) * r1, centre.y + std::sin(a) * r1,
                       centre.x + std::cos(a) * r2, centre.y + std::sin(a) * r2,
                       isSel ? 3.2f : 1.9f);
        }

        // Brass bushing & subtle cinnabar voice-activity glow ring under the chicken-head knob
        const float bushR = knobR * 0.88f;
        g.setColour(gateOpen ? juce::Colour(0x58B02416) : juce::Colour(0x2228180C));
        g.fillEllipse(centre.x - bushR, centre.y - bushR, bushR * 2.0f, bushR * 2.0f);
        g.setColour(juce::Colour(0xCC8B6935));
        g.drawEllipse(centre.x - bushR, centre.y - bushR, bushR * 2.0f, bushR * 2.0f, 1.8f);

        const float targetAngle = getElementAngle(selectedIndex) + juce::MathConstants<float>::halfPi;
        FengShuiLookAndFeel::drawChickenHeadKnob(g, centre, knobR * 1.12f, targetAngle, true);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced(4.0f);
        const auto centre = bounds.getCentre();
        const float R = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float plateR = R * 0.96f;
        const float knobR = plateR * 0.30f;

        dragStartY = e.position.y;
        dragStartCyclePos = elementToCyclePos(selectedIndex);

        if (e.position.getDistanceFrom(centre) <= knobR)
        {
            draggingCenterKnob = true;
            return;
        }

        draggingCenterKnob = false;
        selectNearestToPoint(e.position, centre, plateR * 0.64f);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced(4.0f);
        const auto centre = bounds.getCentre();
        if (draggingCenterKnob)
        {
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

    // 木(1): -90° Top, 火(3): -162° Upper-Left, 土(4): +126° Lower-Left, 金(0): +54° Lower-Right, 水(2): -18° Upper-Right
    static float getElementAngle(int elIdx)
    {
        constexpr float deg2rad = juce::MathConstants<float>::pi / 180.0f;
        switch (elIdx)
        {
            case 1: return  -90.0f * deg2rad;
            case 3: return -162.0f * deg2rad;
            case 4: return  126.0f * deg2rad;
            case 0: return   54.0f * deg2rad;
            case 2: return  -18.0f * deg2rad;
            default: return -90.0f * deg2rad;
        }
    }

    static int elementToCyclePos(int elIdx)
    {
        static constexpr std::array<int, 5> map = { 3, 0, 4, 1, 2 };
        return map[static_cast<std::size_t>(juce::jlimit(0, 4, elIdx))];
    }

    static int cyclePosToElement(int pos)
    {
        static constexpr std::array<int, 5> rev = { 1, 3, 4, 0, 2 };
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
