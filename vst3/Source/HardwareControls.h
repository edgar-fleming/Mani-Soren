#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <optional>

namespace CssDraw
{
    void boxShadow (juce::Graphics&, const juce::Path& shape, juce::Colour, float blur, juce::Point<float> offset);
    void insetShadow (juce::Graphics&, const juce::Path& shape, juce::Colour, float blur, juce::Point<float> offset);
    juce::ColourGradient radial (juce::Rectangle<float> box, float fx, float fy,
                                 std::initializer_list<std::pair<float, juce::Colour>> stops, float radiusOfWidth = -1);
    juce::ColourGradient linear (juce::Rectangle<float> box, juce::Point<float> from, juce::Point<float> to,
                                 std::initializer_list<std::pair<float, juce::Colour>> stops);

    void rackScrew (juce::Graphics&, juce::Point<float> topLeft, bool small);
    void brassTrimScrew (juce::Graphics&, juce::Point<float> topLeft);
}

struct RadialMark
{
    enum class Icon { none, HP, LP, BAND_PASS, BAND_REJECT, WIDE_MID, CIRCLE_OPEN, CIRCLE_DETENT, CIRCLE_SOLID };

    float angle;
    juce::String label {};
    Icon icon = Icon::none;
    juce::String subLabel {};
    bool major = false;
    std::optional<double> value {};
    bool dim = false;
};

struct KnobOption
{
    double value;
    juce::String label;
};

class HardwareKnob : public juce::Component, public juce::TooltipClient
{
public:
    struct Config
    {
        std::vector<RadialMark> marks;
        std::vector<KnobOption> options;
        double min = 0, max = 100, step = 1;
        double defaultValue = 0;
        float angleMin = -135, angleMax = 135;
        float size = 52;
        bool invertDirection = false;
        bool centerDetent = false;
        std::function<juce::String (double)> formatTooltip;
    };

    explicit HardwareKnob (Config);

    float getContainerSize() const { return config.size + 44; }
    static constexpr float labelMargin = 16;

    void setValue (double);
    double getValue() const { return value; }

    std::function<void (double)> onChange;
    std::function<void()> onDragStart, onDragEnd;
    std::function<void (const juce::String&)> onReadoutChange;
    void updateReadout();

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::String getTooltip() override;
    bool hitTest (int x, int y) override;

private:
    juce::Point<float> inContainer (juce::Point<float> local) const { return local - juce::Point<float> (labelMargin, labelMargin); }
    float currentAngle() const;
    int optionIndex() const;
    bool isOverBody (juce::Point<float>) const;
    int markAt (juce::Point<float>) const;
    juce::Rectangle<float> markBounds (const RadialMark&) const;
    void paintBody (juce::Graphics&) const;

    Config config;
    double value = 0;
    bool isDragging = false, isHovered = false;
    int hoveredMark = -1, pressedMark = -1;
    float dragStartScreenY = 0;
    double startVal = 0;
    juce::Point<float> lastMouse;
};

class HardwareToggle : public juce::Component
{
public:
    enum class LabelPlacement { vertical, rightMiddle };

    HardwareToggle (std::vector<KnobOption> options, LabelPlacement = LabelPlacement::vertical, bool large = false);

    void setColumnPosition (float centreX, float top);

    void setValue (double);
    std::function<void (double)> onChange;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool hitTest (int x, int y) override;

private:
    struct Region { juce::Rectangle<float> bounds; int option; };
    std::vector<Region> regions() const;
    int regionAt (juce::Point<float>) const;
    int activeIndex() const;
    juce::Rectangle<float> switchBounds() const;
    void paintSwitch (juce::Graphics&, juce::Rectangle<float> box) const;

    std::vector<KnobOption> options;
    LabelPlacement placement;
    bool large;
    double value = 0;
    int hovered = -2, pressed = -2;
    static constexpr float sideMargin = 50;
};

class SignalLed : public juce::Component, public juce::SettableTooltipClient
{
public:
    SignalLed();
    void setStatus (int);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    static constexpr float glowMargin = 12;

private:
    int status = 0;
};

class BiasMatrix : public juce::Component
{
public:
    BiasMatrix();
    void setState (bool power, float l1, float l2, float r1, float r2);
    void paint (juce::Graphics&) override;
    static constexpr float glowMargin = 12;

private:
    bool power = true;
    std::array<int, 4> activeRows { 2, 2, 2, 2 };
};

class JewelLamp : public juce::Component
{
public:
    JewelLamp();
    void setActive (bool);
    void paint (juce::Graphics&) override;
    static constexpr float glowMargin = 30;

private:
    bool active = true;
};
