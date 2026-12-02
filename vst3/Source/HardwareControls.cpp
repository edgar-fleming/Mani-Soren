#include "HardwareControls.h"
#include "FaceplateFonts.h"
#include "Palette.h"

using juce::Colour;
using juce::Path;
using juce::Point;
using juce::Rectangle;

namespace
{
    constexpr float pi = juce::MathConstants<float>::pi;

    Colour rgba (int r, int g, int b, float a) { return Colour ((juce::uint8) r, (juce::uint8) g, (juce::uint8) b, a); }

    Path circle (Rectangle<float> box)
    {
        Path p;
        p.addEllipse (box);
        return p;
    }

    void drawBorder (juce::Graphics& g, Rectangle<float> box, Colour colour, float width = 1.0f)
    {
        g.setColour (colour);
        g.drawEllipse (box.reduced (width * 0.5f), width);
    }

    void fillEllipseWithSvgRadial (juce::Graphics& g, Point<float> centre, float rx, float ry,
                                   float cx, float cy, float r,
                                   std::initializer_list<std::pair<float, Colour>> stops, float opacity = 1.0f)
    {
        juce::Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::scale (1.0f, ry / rx, centre.x, centre.y));
        const auto box = Rectangle<float> (rx * 2, rx * 2).withCentre (centre);
        g.setGradientFill (CssDraw::radial (box, cx, cy, stops, r));
        g.setOpacity (opacity);
        g.fillEllipse (box);
    }

    void drawText (juce::Graphics& g, const juce::String& text, const juce::Font& font, Rectangle<float> box, Colour colour)
    {
        g.setFont (font);
        g.setColour (colour);
        g.drawText (text, box.withSizeKeepingCentre (box.getWidth() + 60, box.getHeight()), juce::Justification::centred, false);
    }

    float textWidth (const juce::String& text, const juce::Font& font)
    {
        return juce::GlyphArrangement::getStringWidth (font, text);
    }
}

void CssDraw::boxShadow (juce::Graphics& g, const Path& shape, Colour colour, float blur, Point<float> offset)
{
    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::translation (offset));
    juce::DropShadow (colour, juce::jmax (1, juce::roundToInt (blur)), {}).drawForPath (g, shape);
}

void CssDraw::insetShadow (juce::Graphics& g, const Path& shape, Colour colour, float blur, Point<float> offset)
{
    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (shape);
    Path outside;
    outside.addRectangle (shape.getBounds().expanded (blur * 2 + offset.getDistanceFromOrigin() + 2));
    outside.addPath (shape);
    outside.setUsingNonZeroWinding (false);
    boxShadow (g, outside, colour, blur, offset);
}

juce::ColourGradient CssDraw::radial (Rectangle<float> box, float fx, float fy,
                                      std::initializer_list<std::pair<float, Colour>> stops, float radiusOfWidth)
{
    const Point<float> centre (box.getX() + fx * box.getWidth(), box.getY() + fy * box.getHeight());
    float radius = radiusOfWidth * box.getWidth();
    if (radiusOfWidth < 0)
        for (auto corner : { box.getTopLeft(), box.getTopRight(), box.getBottomLeft(), box.getBottomRight() })
            radius = juce::jmax (radius, centre.getDistanceFrom (corner));

    juce::ColourGradient gradient;
    gradient.point1 = centre;
    gradient.point2 = centre.translated (radius, 0);
    gradient.isRadial = true;
    for (auto& [position, colour] : stops)
        gradient.addColour (position, colour);
    return gradient;
}

juce::ColourGradient CssDraw::linear (Rectangle<float> box, Point<float> from, Point<float> to,
                                      std::initializer_list<std::pair<float, Colour>> stops)
{
    juce::ColourGradient gradient;
    gradient.point1 = { box.getX() + from.x * box.getWidth(), box.getY() + from.y * box.getHeight() };
    gradient.point2 = { box.getX() + to.x * box.getWidth(), box.getY() + to.y * box.getHeight() };
    gradient.isRadial = false;
    for (auto& [position, colour] : stops)
        gradient.addColour (position, colour);
    return gradient;
}

void CssDraw::rackScrew (juce::Graphics& g, Point<float> topLeft, bool small)
{
    const auto box = Rectangle<float> (topLeft.x, topLeft.y, small ? 12.0f : 16.0f, small ? 12.0f : 16.0f);
    const auto shape = circle (box);

    boxShadow (g, shape, rgba (0, 0, 0, 0.95f), 3, { 0, 1 });
    g.setGradientFill (linear (box, { 0, 1 }, { 1, 0 }, { { 0.0f, Palette::neutral900 }, { 0.5f, Palette::neutral700 }, { 1.0f, Palette::neutral800 } }));
    g.fillPath (shape);
    insetShadow (g, shape, rgba (255, 255, 255, 0.2f), 1, { 0, 1 });
    drawBorder (g, box, Palette::neutral700.withAlpha (0.7f));

    const float s = small ? 6.0f : 8.0f;
    const auto socket = Rectangle<float> (s, s).withCentre (box.getCentre());
    Path hex;
    hex.startNewSubPath (socket.getX() + 0.25f * s, socket.getY());
    hex.lineTo (socket.getX() + 0.75f * s, socket.getY());
    hex.lineTo (socket.getRight(), socket.getCentreY());
    hex.lineTo (socket.getX() + 0.75f * s, socket.getBottom());
    hex.lineTo (socket.getX() + 0.25f * s, socket.getBottom());
    hex.lineTo (socket.getX(), socket.getCentreY());
    hex.closeSubPath();

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (hex);
    g.setColour (Palette::neutral950);
    g.fillEllipse (socket);
    drawBorder (g, socket, Palette::neutral800);
}

void CssDraw::brassTrimScrew (juce::Graphics& g, Point<float> topLeft)
{
    const auto box = Rectangle<float> (topLeft.x, topLeft.y, 10, 10);
    g.setColour (Palette::neutral950);
    g.fillEllipse (box);
    insetShadow (g, circle (box), rgba (0, 0, 0, 0.05f), 4, { 0, 2 });
    drawBorder (g, box, Palette::neutral800);

    const auto brass = Rectangle<float> (6, 6).withCentre (box.getCentre());
    g.setGradientFill (linear (brass, { 0, 1 }, { 1, 0 }, { { 0.0f, Palette::amber800 }, { 0.5f, Palette::amber500 }, { 1.0f, Palette::amber300 } }));
    g.fillEllipse (brass);

    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::rotation (pi / 4, box.getCentreX(), box.getCentreY()));
    g.setColour (Palette::neutral950);
    g.fillRect (Rectangle<float> (6, 1).withCentre (box.getCentre()));
}

static void drawMarkIcon (juce::Graphics& g, RadialMark::Icon icon, Rectangle<float> box)
{
    using Icon = RadialMark::Icon;
    g.setColour (Palette::neutral200);

    if (icon == Icon::CIRCLE_OPEN || icon == Icon::CIRCLE_SOLID || icon == Icon::CIRCLE_DETENT)
    {
        const float k = box.getWidth() / 10.0f;
        const auto c = box.getCentre();
        if (icon == Icon::CIRCLE_SOLID)
        {
            g.fillEllipse (Rectangle<float> (6.8f * k, 6.8f * k).withCentre (c));
            return;
        }
        g.drawEllipse (Rectangle<float> (6.4f * k, 6.4f * k).withCentre (c), 1.2f * k);
        if (icon == Icon::CIRCLE_DETENT)
            g.drawLine (box.getX() + 1 * k, c.y, box.getX() + 9 * k, c.y, 1.2f * k);
        return;
    }

    const auto x = box.getX(), y = box.getY();
    Path p;
    switch (icon)
    {
        case Icon::HP:
            p.startNewSubPath (x + 1, y + 8.5f);
            p.quadraticTo (x + 5, y + 8.5f, x + 7.5f, y + 4.5f);
            p.quadraticTo (x + 9.5f, y + 1.8f, x + 17, y + 1.8f);
            break;
        case Icon::LP:
            p.startNewSubPath (x + 1, y + 1.8f);
            p.quadraticTo (x + 8.5f, y + 1.8f, x + 10.5f, y + 4.5f);
            p.quadraticTo (x + 13, y + 8.5f, x + 17, y + 8.5f);
            break;
        case Icon::BAND_PASS:
            p.startNewSubPath (x + 1, y + 8.5f);
            p.cubicTo (x + 5.5f, y + 8.5f, x + 6.5f, y + 1.8f, x + 9, y + 1.8f);
            p.cubicTo (x + 11.5f, y + 1.8f, x + 12.5f, y + 8.5f, x + 17, y + 8.5f);
            break;
        case Icon::BAND_REJECT:
            p.startNewSubPath (x + 1, y + 1.8f);
            p.cubicTo (x + 5.5f, y + 1.8f, x + 6.5f, y + 8.5f, x + 9, y + 8.5f);
            p.cubicTo (x + 11.5f, y + 8.5f, x + 12.5f, y + 1.8f, x + 17, y + 1.8f);
            break;
        case Icon::WIDE_MID:
            p.startNewSubPath (x + 1, y + 8.5f);
            p.cubicTo (x + 3.5f, y + 8.5f, x + 4.5f, y + 2, x + 9, y + 2);
            p.cubicTo (x + 13.5f, y + 2, x + 14.5f, y + 8.5f, x + 17, y + 8.5f);
            break;
        case Icon::none:
        case Icon::CIRCLE_OPEN:
        case Icon::CIRCLE_DETENT:
        case Icon::CIRCLE_SOLID:
            return;
    }
    g.strokePath (p, juce::PathStrokeType (1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

static bool isCircleIcon (RadialMark::Icon icon)
{
    return icon == RadialMark::Icon::CIRCLE_OPEN || icon == RadialMark::Icon::CIRCLE_SOLID || icon == RadialMark::Icon::CIRCLE_DETENT;
}

HardwareKnob::HardwareKnob (Config c) : config (std::move (c))
{
    value = config.defaultValue;
    const auto s = juce::roundToInt (getContainerSize() + 2 * labelMargin);
    setSize (s, s);
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

void HardwareKnob::setValue (double v)
{
    if (v == value)
        return;
    value = v;
    repaint();
    updateReadout();
}

int HardwareKnob::optionIndex() const
{
    for (size_t i = 0; i < config.options.size(); ++i)
        if (config.options[i].value == value)
            return (int) i;
    return -1;
}

float HardwareKnob::currentAngle() const
{
    if (! config.options.empty())
    {
        const auto idx = juce::jmax (0, optionIndex());
        const float frac = config.options.size() > 1 ? (float) idx / (float) (config.options.size() - 1) : 0.5f;
        return config.angleMin + frac * (config.angleMax - config.angleMin);
    }
    const auto rawFrac = (float) juce::jlimit (0.0, 1.0, (value - config.min) / (config.max - config.min));
    const auto frac = config.invertDirection ? 1.0f - rawFrac : rawFrac;
    return config.angleMin + frac * (config.angleMax - config.angleMin);
}

void HardwareKnob::updateReadout()
{
    if (! onReadoutChange)
        return;
    if (! (isDragging || isHovered))
    {
        onReadoutChange ({});
        return;
    }
    if (! config.options.empty())
        onReadoutChange (config.formatTooltip ? config.formatTooltip (value)
                                              : config.options[(size_t) juce::jmax (0, optionIndex())].label);
    else
        onReadoutChange (config.formatTooltip ? config.formatTooltip (value) : juce::String (value));
}

bool HardwareKnob::isOverBody (Point<float> p) const
{
    const float c = getContainerSize() / 2;
    return p.getDistanceFrom ({ c, c }) <= config.size / 2;
}

Rectangle<float> HardwareKnob::markBounds (const RadialMark& mark) const
{
    const float c = getContainerSize() / 2;
    const float rad = (mark.angle - 90) * pi / 180;
    const bool curveIcon = mark.icon != RadialMark::Icon::none && ! isCircleIcon (mark.icon);
    const float labelRadius = config.size / 2 + 15 + (curveIcon ? 4.0f : 0.0f);
    const Point<float> at (c + std::cos (rad) * labelRadius, c + std::sin (rad) * labelRadius);

    if (mark.icon == RadialMark::Icon::none)
    {
        const auto font = FaceplateFonts::dmSansMedium (9.5f, -0.2375f, true);
        return Rectangle<float> (textWidth (mark.label, font), font.getHeight()).withCentre (at.translated (0, 2.15f));
    }
    if (isCircleIcon (mark.icon))
    {
        const float s = mark.icon == RadialMark::Icon::CIRCLE_DETENT ? 10.0f : 9.0f;
        return Rectangle<float> (s, s).withCentre (at);
    }
    const float h = mark.subLabel.isEmpty() ? 10.0f : 20.0f;
    return Rectangle<float> (18, h).withCentre (at);
}

int HardwareKnob::markAt (Point<float> p) const
{
    for (size_t i = 0; i < config.marks.size(); ++i)
    {
        const auto& mark = config.marks[i];
        if (mark.value.has_value() && (mark.label.isNotEmpty() || mark.icon != RadialMark::Icon::none)
            && markBounds (mark).contains (p))
            return (int) i;
    }
    return -1;
}

void HardwareKnob::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::translation (labelMargin, labelMargin));
    const float c = getContainerSize() / 2;
    const float tickRadius = config.size / 2 + 4;

    for (size_t i = 0; i < config.marks.size(); ++i)
    {
        const auto& mark = config.marks[i];
        const float rad = (mark.angle - 90) * pi / 180;
        const float cosA = std::cos (rad), sinA = std::sin (rad);
        if (mark.major)
        {
            g.setColour (mark.dim ? rgba (150, 154, 160, 0.8f) : rgba (235, 238, 242, 0.85f));
            Path tick;
            tick.startNewSubPath (c + cosA * (tickRadius - 1), c + sinA * (tickRadius - 1));
            tick.lineTo (c + cosA * (tickRadius + 4.5f), c + sinA * (tickRadius + 4.5f));
            g.strokePath (tick, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else
        {
            g.setColour (rgba (200, 205, 212, 0.6f));
            g.fillEllipse (Rectangle<float> (2, 2).withCentre ({ c + cosA * (tickRadius + 1.5f), c + sinA * (tickRadius + 1.5f) }));
        }

        if (mark.label.isEmpty() && mark.icon == RadialMark::Icon::none)
            continue;

        const auto box = markBounds (mark);
        if (mark.icon == RadialMark::Icon::none)
        {
            const bool hot = (int) i == hoveredMark;
            drawText (g, mark.label, FaceplateFonts::dmSansMedium (9.5f, -0.2375f, true), box,
                      hot ? juce::Colours::white : mark.dim ? rgba (150, 154, 160, 1.0f) : Palette::neutral100);
        }
        else
        {
            const bool circleIcon = isCircleIcon (mark.icon);
            const auto iconBox = circleIcon ? box : box.withHeight (10).withWidth (18);
            drawMarkIcon (g, mark.icon, iconBox);
            if (mark.subLabel.isNotEmpty())
                drawText (g, mark.subLabel, FaceplateFonts::dmSansMedium (8.0f, -0.2f), box.withTrimmedTop (10).withHeight (8),
                          Palette::neutral200);
        }
    }

    paintBody (g);
}

void HardwareKnob::paintBody (juce::Graphics& g) const
{
    const float c = getContainerSize() / 2;
    const float size = config.size;
    const auto body = Rectangle<float> (size, size).withCentre ({ c, c });
    const auto rotation = juce::AffineTransform::rotation (currentAngle() * pi / 180, c, c);

    const auto bodyShape = circle (body);
    CssDraw::boxShadow (g, bodyShape, rgba (0, 0, 0, 0.85f), 4, { 0, 2 });
    CssDraw::boxShadow (g, bodyShape, rgba (0, 0, 0, 0.92f), 16, { 0, 8 });

    {
        juce::Graphics::ScopedSaveState state (g);
        g.addTransform (rotation);
        g.setColour (Colour (0xff111317));
        g.fillEllipse (body);
        g.setColour (Colour (0xff272a30));
        for (int i = 0; i < 60; ++i)
        {
            Path wedge;
            const float from = (float) i * 6.0f * pi / 180;
            wedge.addPieSegment (body, from, from + 3.0f * pi / 180, 0.0f);
            g.fillPath (wedge);
        }
    }
    drawBorder (g, body, Palette::neutral800);

    const auto cap = body.reduced (4);
    const auto capShape = circle (cap);
    g.setGradientFill (CssDraw::radial (cap, 0.38f, 0.32f, { { 0.0f, Colour (0xff2b2e34) }, { 0.65f, Colour (0xff17191d) }, { 1.0f, Colour (0xff0e0f12) } }));
    g.fillPath (capShape);
    CssDraw::insetShadow (g, capShape, rgba (0, 0, 0, 0.9f), 4, { 0, -2 });
    CssDraw::insetShadow (g, capShape, rgba (255, 255, 255, 0.12f), 1, { 0, 1 });
    drawBorder (g, cap, Palette::neutral700.withAlpha (0.4f));

    const auto dish = body.reduced (8);
    g.setGradientFill (CssDraw::linear (dish, { 0.5f, 0 }, { 0.5f, 1 }, { { 0.0f, Colour (0xff1a1c20) }, { 1.0f, Colour (0xff111215) } }));
    g.fillEllipse (dish);
    drawBorder (g, dish, rgba (0, 0, 0, 0.5f));

    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (rotation);
    const float pointerHeight = (float) juce::roundToInt (size * 0.34f);
    const auto pointer = Rectangle<float> (2.2f, pointerHeight).withCentre ({ c, body.getY() + 3 + pointerHeight / 2 });
    Path pointerShape;
    pointerShape.addRoundedRectangle (pointer, 1.1f);
    CssDraw::boxShadow (g, pointerShape, rgba (255, 255, 255, 0.45f), 2, {});
    g.setColour (Palette::neutral100);
    g.fillPath (pointerShape);
}

void HardwareKnob::mouseEnter (const juce::MouseEvent& e)
{
    isHovered = true;
    mouseMove (e);
    updateReadout();
}

void HardwareKnob::mouseExit (const juce::MouseEvent&)
{
    isHovered = false;
    if (hoveredMark != -1)
    {
        hoveredMark = -1;
        repaint();
    }
    updateReadout();
}

void HardwareKnob::mouseMove (const juce::MouseEvent& e)
{
    lastMouse = inContainer (e.position);
    const int mark = markAt (lastMouse);
    if (mark != hoveredMark)
    {
        hoveredMark = mark;
        repaint();
    }
    setMouseCursor (isOverBody (lastMouse) ? juce::MouseCursor::UpDownResizeCursor
                    : mark >= 0             ? juce::MouseCursor::PointingHandCursor
                                            : juce::MouseCursor::NormalCursor);
}

void HardwareKnob::mouseDown (const juce::MouseEvent& e)
{
    pressedMark = markAt (inContainer (e.position));
    if (! isOverBody (inContainer (e.position)))
        return;

    isDragging = true;
    dragStartScreenY = e.getScreenPosition().toFloat().y;
    startVal = config.options.empty() ? value : (double) juce::jmax (0, optionIndex());
    if (onDragStart) onDragStart();
    updateReadout();
}

void HardwareKnob::mouseDrag (const juce::MouseEvent& e)
{
    if (! isDragging)
        return;

    const double deltaY = dragStartScreenY - e.getScreenPosition().toFloat().y;
    const double speed = e.mods.isShiftDown() ? 0.25 : 1.0;

    if (! config.options.empty())
    {
        const int stepChange = (int) std::floor ((deltaY / 28) * speed + 0.5);
        const int newIdx = juce::jlimit (0, (int) config.options.size() - 1, (int) startVal + stepChange);
        if (onChange) onChange (config.options[(size_t) newIdx].value);
        return;
    }

    const double dirSign = config.invertDirection ? -1 : 1;
    const double range = config.max - config.min;
    double newVal = startVal + dirSign * (deltaY / 145) * range * speed;
    newVal = std::floor (newVal / config.step + 0.5) * config.step;

    if (config.centerDetent)
    {
        const double center = (config.min + config.max) / 2;
        if (std::abs (newVal - center) < config.step * 1.5)
            newVal = center;
    }

    newVal = juce::jlimit (config.min, config.max, newVal);
    if (onChange) onChange (std::round (newVal * 100) / 100);
}

void HardwareKnob::mouseUp (const juce::MouseEvent& e)
{
    if (isDragging)
    {
        isDragging = false;
        if (onDragEnd) onDragEnd();
        updateReadout();
    }

    const int mark = markAt (inContainer (e.position));
    if (mark >= 0 && mark == pressedMark && onChange)
        onChange (*config.marks[(size_t) mark].value);
    pressedMark = -1;
}

void HardwareKnob::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (isOverBody (inContainer (e.position)) && onChange)
        onChange (config.defaultValue);
}

void HardwareKnob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (! isOverBody (inContainer (e.position)) || wheel.deltaY == 0 || ! onChange)
        return;

    const int dir = wheel.deltaY > 0 ? 1 : -1;

    if (! config.options.empty())
    {
        const int idx = optionIndex();
        const int nextIdx = juce::jlimit (0, (int) config.options.size() - 1, idx + dir);
        onChange (config.options[(size_t) nextIdx].value);
        return;
    }

    const double dirSign = config.invertDirection ? -1 : 1;
    double newVal = value + dir * dirSign * config.step;
    newVal = std::floor (newVal / config.step + 0.5) * config.step;
    newVal = juce::jlimit (config.min, config.max, newVal);
    onChange (std::round (newVal * 100) / 100);
}

juce::String HardwareKnob::getTooltip()
{
    return isOverBody (lastMouse) ? "Drag up/down, scroll wheel, or double-click to reset" : juce::String();
}

bool HardwareKnob::hitTest (int x, int y)
{
    const auto p = inContainer ({ (float) x, (float) y });
    const float c = getContainerSize();
    if (Rectangle<float> (0, 0, c, c).contains (p))
        return true;
    for (auto& mark : config.marks)
        if ((mark.label.isNotEmpty() || mark.icon != RadialMark::Icon::none) && markBounds (mark).contains (p))
            return true;
    return false;
}

HardwareToggle::HardwareToggle (std::vector<KnobOption> opts, LabelPlacement p, bool isLarge)
    : options (std::move (opts)), placement (p), large (isLarge)
{
    value = options.front().value;
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

void HardwareToggle::setColumnPosition (float centreX, float top)
{
    const float height = large ? 52.0f : 59.0f;
    setBounds (juce::roundToInt (centreX - 16 - sideMargin), juce::roundToInt (top),
               juce::roundToInt (32 + 2 * sideMargin), juce::roundToInt (height));
}

void HardwareToggle::setValue (double v)
{
    if (v == value)
        return;
    value = v;
    repaint();
}

int HardwareToggle::activeIndex() const
{
    for (size_t i = 0; i < options.size(); ++i)
        if (options[i].value == value)
            return (int) i;
    return 0;
}

Rectangle<float> HardwareToggle::switchBounds() const
{
    const float w = large ? 46.0f : 32.0f, h = large ? 52.0f : 36.0f;
    const float top = options.front().label.isEmpty() ? 0.0f : 11.5f;
    return { (float) getWidth() / 2 - w / 2, top, w, h };
}

std::vector<HardwareToggle::Region> HardwareToggle::regions() const
{
    std::vector<Region> result;
    const auto sw = switchBounds();
    const auto edgeFont = FaceplateFonts::dmSansMedium (9.5f, -0.2375f);
    const auto midFont = FaceplateFonts::dmSansMedium (9.0f);
    const float cx = (float) getWidth() / 2;

    if (options.front().label.isNotEmpty())
        result.push_back ({ Rectangle<float> (textWidth (options.front().label, edgeFont), 9.5f).withCentre ({ cx, 4.75f }), 0 });

    if (options.size() == 3)
    {
        const auto& mid = options[1].label;
        const float w = textWidth (mid, midFont);
        const float x = placement == LabelPlacement::vertical ? sw.getCentreX() - 8.8f - w : sw.getX() + 29;
        result.push_back ({ Rectangle<float> (x, sw.getCentreY() - 4.5f, w, 9.0f), 1 });
    }

    const auto& last = options.back().label;
    if (last.isNotEmpty())
        result.push_back ({ Rectangle<float> (textWidth (last, edgeFont), 9.5f).withCentre ({ cx, sw.getBottom() + 2 + 4.75f }),
                            (int) options.size() - 1 });

    result.push_back ({ sw, -1 });
    return result;
}

int HardwareToggle::regionAt (Point<float> p) const
{
    for (auto& r : regions())
        if (r.bounds.contains (p))
            return r.option;
    return -2;
}

bool HardwareToggle::hitTest (int x, int y)
{
    return regionAt ({ (float) x, (float) y }) != -2;
}

void HardwareToggle::mouseMove (const juce::MouseEvent& e)
{
    const int r = regionAt (e.position);
    if (r != hovered)
    {
        hovered = r;
        repaint();
    }
    setMouseCursor (r != -2 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void HardwareToggle::mouseExit (const juce::MouseEvent&)
{
    hovered = -2;
    repaint();
}

void HardwareToggle::mouseDown (const juce::MouseEvent& e)
{
    pressed = regionAt (e.position);
    repaint();
}

void HardwareToggle::mouseUp (const juce::MouseEvent& e)
{
    const int r = regionAt (e.position);
    const int wasPressed = pressed;
    pressed = -2;
    repaint();

    if (r != wasPressed || r == -2 || ! onChange)
        return;
    if (r == -1)
        onChange (options[(size_t) ((activeIndex() + 1) % (int) options.size())].value);
    else
        onChange (options[(size_t) r].value);
}

void HardwareToggle::paint (juce::Graphics& g)
{
    const int active = activeIndex();
    const auto inactive = Palette::neutral300.withAlpha (0.8f);

    for (auto& r : regions())
    {
        if (r.option < 0)
            continue;
        const bool white = r.option == active || r.option == hovered;
        const bool mid = options.size() == 3 && r.option == 1;
        drawText (g, options[(size_t) r.option].label,
                  mid ? FaceplateFonts::dmSansMedium (9.0f) : FaceplateFonts::dmSansMedium (9.5f, -0.2375f),
                  r.bounds, white ? juce::Colours::white : inactive);
    }

    const auto sw = switchBounds();
    juce::Graphics::ScopedSaveState state (g);
    if (pressed == -1)
        g.addTransform (juce::AffineTransform::scale (0.97f, 0.97f, sw.getCentreX(), sw.getCentreY()));

    if (hovered != -1)
    {
        paintSwitch (g, sw);
        return;
    }

    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    const auto area = sw.expanded (8);
    juce::Image image (juce::Image::ARGB, juce::roundToInt (area.getWidth() * scale), juce::roundToInt (area.getHeight() * scale), true);
    {
        juce::Graphics ig (image);
        ig.addTransform (juce::AffineTransform::translation (-area.getX(), -area.getY()).scaled (scale));
        paintSwitch (ig, sw);
    }
    juce::Image::BitmapData pixels (image, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < pixels.height; ++y)
        for (int x = 0; x < pixels.width; ++x)
        {
            const auto p = pixels.getPixelColour (x, y);
            pixels.setPixelColour (x, y, Colour::fromFloatRGBA (juce::jmin (1.0f, p.getFloatRed() * 1.1f),
                                                                juce::jmin (1.0f, p.getFloatGreen() * 1.1f),
                                                                juce::jmin (1.0f, p.getFloatBlue() * 1.1f), p.getFloatAlpha()));
        }
    g.drawImage (image, area);
}

void HardwareToggle::paintSwitch (juce::Graphics& g, Rectangle<float> box) const
{
    const float s = large ? 1.42f : 1.0f;
    const float cx = box.getCentreX(), cy = box.getCentreY();
    const int active = activeIndex();
    const int leverPos = options.size() == 3 ? (active == 0 ? -1 : active == 1 ? 0 : 1) : (active == 0 ? -1 : 1);

    auto circleAt = [] (float x, float y, float r) { return Rectangle<float> (r * 2, r * 2).withCentre ({ x, y }); };
    const auto washerStops = { std::pair { 0.0f, Colour (0xffd8dce3) }, { 0.28f, Colour (0xff7d838d) }, { 0.52f, Colour (0xffeceff4) },
                               { 0.78f, Colour (0xff454952) }, { 1.0f, Colour (0xff9aa0aa) } };
    const auto nutStops = { std::pair { 0.0f, Colour (0xfff3f4f6) }, { 0.25f, Colour (0xffb0b5bf) }, { 0.52f, Colour (0xff5c616a) },
                            { 0.78f, Colour (0xff898f99) }, { 1.0f, Colour (0xff2c3037) } };
    const auto shaftStops = { std::pair { 0.0f, Colour (0xff1b1d22) }, { 0.16f, Colour (0xff848994) }, { 0.34f, Colour (0xffffffff) },
                              { 0.48f, Colour (0xffe5e7eb) }, { 0.72f, Colour (0xff484d57) }, { 0.88f, Colour (0xff9da2ad) },
                              { 1.0f, Colour (0xff16181c) } };
    const auto tipStops = { std::pair { 0.0f, Colour (0xffffffff) }, { 0.26f, Colour (0xfff4f5f7) }, { 0.56f, Colour (0xff989ea8) },
                            { 0.84f, Colour (0xff383d46) }, { 1.0f, Colour (0xff111318) } };
    const auto batStroke = rgba (14, 16, 20, 0.8f);

    g.setColour (rgba (0, 0, 0, 0.78f));
    g.fillEllipse (circleAt (cx, cy + 1.1f * s, (large ? 13.8f : 9.8f) * s));

    const auto washer = circleAt (cx, cy, (large ? 13.0f : 9.1f) * s);
    g.setGradientFill (CssDraw::linear (washer, { 0.12f, 0.08f }, { 0.88f, 0.92f }, washerStops));
    g.fillEllipse (washer);
    g.setColour (rgba (255, 255, 255, 0.24f));
    g.drawEllipse (washer, 0.55f);
    g.setColour (rgba (0, 0, 0, 0.72f));
    g.drawEllipse (washer, 0.75f);

    if (large)
    {
        const float knurlR = 11.4f * s;
        const auto collar = circleAt (cx, cy, knurlR);
        g.setGradientFill (CssDraw::linear (collar, { 0, 0 }, { 1, 1 }, nutStops));
        g.fillEllipse (collar);
        g.setColour (Colour (0xff18181b));
        g.drawEllipse (collar, 0.85f);
        for (int i = 0; i < 28; ++i)
        {
            const float a = 2 * pi * (float) i / 28;
            g.setColour (i % 2 == 0 ? rgba (0, 0, 0, 0.62f) : rgba (255, 255, 255, 0.34f));
            g.drawLine (cx + (knurlR - 1.7f * s) * std::cos (a), cy + (knurlR - 1.7f * s) * std::sin (a),
                        cx + knurlR * std::cos (a), cy + knurlR * std::sin (a), 1.05f);
        }
        const auto inner = circleAt (cx, cy, knurlR - 2.3f * s);
        g.setGradientFill (CssDraw::linear (inner, { 0.12f, 0.08f }, { 0.88f, 0.92f }, washerStops));
        g.fillEllipse (inner);
        g.setColour (rgba (255, 255, 255, 0.3f));
        g.drawEllipse (inner, 0.6f);
    }
    else
    {
        const float hexR = 7.8f * s;
        Path hex;
        for (int i = 0; i < 6; ++i)
        {
            const float a = pi / 3 * (float) i + pi / 6;
            const Point<float> v (cx + hexR * std::cos (a), cy + hexR * std::sin (a));
            if (i == 0) hex.startNewSubPath (v); else hex.lineTo (v);
        }
        hex.closeSubPath();
        g.setGradientFill (CssDraw::linear (hex.getBounds(), { 0, 0 }, { 1, 1 }, nutStops));
        g.fillPath (hex);
        g.setColour (Colour (0xff17191d));
        g.strokePath (hex, juce::PathStrokeType (0.75f, juce::PathStrokeType::curved));
        g.setColour (rgba (255, 255, 255, 0.26f));
        g.drawEllipse (circleAt (cx, cy, 5.5f * s), 0.55f);
    }

    const auto bushing = circleAt (cx, cy, 4.7f * s);
    g.setGradientFill (CssDraw::radial (bushing, 0.38f, 0.32f, { { 0.0f, Colour (0xffe2e5ea) }, { 0.5f, Colour (0xff7b818c) }, { 0.85f, Colour (0xff32363e) }, { 1.0f, Colour (0xff14161a) } }, 0.68f));
    g.fillEllipse (bushing);
    g.setColour (Colour (0xff0f1115));
    g.drawEllipse (bushing, 0.65f);
    g.setColour (Colour (0xff050608));
    g.fillEllipse (circleAt (cx, cy, 3.2f * s));
    g.setColour (rgba (255, 255, 255, 0.14f));
    g.drawEllipse (circleAt (cx, cy, 3.2f * s), 0.45f);

    auto blurredEllipse = [&] (Rectangle<float> e, float alpha)
    {
        CssDraw::boxShadow (g, circle (e), rgba (0, 0, 0, alpha), 3.0f * s, {});
    };
    if (leverPos == -1) blurredEllipse (Rectangle<float> (6.0f * s, 10.0f * s).withCentre ({ cx + 0.7f * s, cy - 4.2f * s }), 0.55f);
    if (leverPos == 0)  blurredEllipse (circleAt (cx + 0.6f * s, cy + 1.6f * s, 3.9f * s), 0.65f);
    if (leverPos == 1)  blurredEllipse (Rectangle<float> (6.8f * s, 15.2f * s).withCentre ({ cx + 0.7f * s, cy + 9.8f * s }), 0.72f);

    auto shaft = [&] (float neckHalf, float tipHalf, float neckY, float tipY, float ry, bool up)
    {
        Path p;
        p.startNewSubPath (cx - neckHalf, neckY);
        p.lineTo (cx - tipHalf, tipY);
        p.addCentredArc (cx, tipY, tipHalf, ry, 0, up ? -pi / 2 : 1.5f * pi, up ? pi / 2 : 0.5f * pi, false);
        p.lineTo (cx + neckHalf, neckY);
        p.closeSubPath();
        g.setGradientFill (CssDraw::linear (p.getBounds(), { 0, 0 }, { 1, 0 }, shaftStops));
        g.fillPath (p);
        g.setColour (batStroke);
        g.strokePath (p, juce::PathStrokeType (0.5f));
    };

    if (leverPos == -1)
    {
        shaft (1.55f * s, 3.05f * s, cy + 0.5f * s, cy - 11.4f * s, 2.85f * s, true);
        fillEllipseWithSvgRadial (g, { cx, cy - 11.6f * s }, 2.95f * s, 2.65f * s, 0.36f, 0.30f, 0.68f, tipStops, 0.95f);
        g.setColour (rgba (0, 0, 0, 0.48f));
        g.fillEllipse (Rectangle<float> (3.1f * s, 1.7f * s).withCentre ({ cx, cy + 0.2f * s }));
    }
    else if (leverPos == 0)
    {
        Path p;
        p.startNewSubPath (cx - 1.75f * s, cy + 0.8f * s);
        p.lineTo (cx - 3.05f * s, cy - 1.0f * s);
        p.lineTo (cx + 3.05f * s, cy - 1.0f * s);
        p.lineTo (cx + 1.75f * s, cy + 0.8f * s);
        p.closeSubPath();
        g.setGradientFill (CssDraw::linear (p.getBounds(), { 0, 0 }, { 1, 0 }, shaftStops));
        g.fillPath (p);
        fillEllipseWithSvgRadial (g, { cx, cy - 0.5f * s }, 3.25f * s, 3.25f * s, 0.36f, 0.30f, 0.68f, tipStops);
        g.setColour (batStroke);
        g.drawEllipse (circleAt (cx, cy - 0.5f * s, 3.25f * s), 0.55f);
    }
    else
    {
        g.setColour (rgba (0, 0, 0, 0.52f));
        g.fillEllipse (Rectangle<float> (3.1f * s, 1.7f * s).withCentre ({ cx, cy - 0.2f * s }));
        shaft (1.55f * s, 3.15f * s, cy - 0.5f * s, cy + 11.8f * s, 2.95f * s, false);
        fillEllipseWithSvgRadial (g, { cx, cy + 12.0f * s }, 3.05f * s, 2.75f * s, 0.36f, 0.30f, 0.68f, tipStops, 0.95f);
    }
}

SignalLed::SignalLed()
{
    setSize (juce::roundToInt (12 + 2 * glowMargin), juce::roundToInt (12 + 2 * glowMargin));
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

void SignalLed::setStatus (int s)
{
    if (s == status)
        return;
    status = s;
    repaint();
}

bool SignalLed::hitTest (int x, int y)
{
    return Rectangle<float> (glowMargin, glowMargin, 12, 12).contains ((float) x, (float) y);
}

void SignalLed::paint (juce::Graphics& g)
{
    const auto ring = Rectangle<float> (glowMargin, glowMargin, 12, 12);
    g.setColour (Palette::neutral950);
    g.fillEllipse (ring);
    drawBorder (g, ring, Palette::neutral800);

    const auto lens = ring.reduced (2);
    const auto lensShape = circle (lens);

    if (status == 0)
    {
        CssDraw::boxShadow (g, lensShape, rgba (0, 0, 0, 0.8f), 2, { 0, 1 });
        g.setGradientFill (CssDraw::radial (lens, 0.35f, 0.30f, { { 0.0f, Colour (0xffd4d4d8) }, { 0.48f, Colour (0xff9ca3af) }, { 1.0f, Colour (0xff52525b) } }));
        g.fillPath (lensShape);
        CssDraw::insetShadow (g, lensShape, rgba (255, 255, 255, 0.45f), 2, { 0, 1 });
        return;
    }

    struct Look { Colour a, b, c; float mid; Colour glow; };
    const Look look = status == 3 ? Look { Colour (0xfffca5a5), Colour (0xffef4444), Colour (0xff991b1b), 0.50f, rgba (239, 68, 68, 0.9f) }
                    : status == 2 ? Look { Colour (0xfffef08a), Colour (0xffeab308), Colour (0xff854d0e), 0.55f, rgba (234, 179, 8, 0.85f) }
                                  : Look { Colour (0xff86efac), Colour (0xff22c55e), Colour (0xff166534), 0.55f, rgba (34, 197, 94, 0.85f) };

    CssDraw::boxShadow (g, lensShape, look.glow, 10, {});
    g.setGradientFill (CssDraw::radial (lens, 0.35f, 0.30f, { { 0.0f, look.a }, { look.mid, look.b }, { 1.0f, look.c } }));
    g.fillPath (lensShape);
    CssDraw::insetShadow (g, lensShape, rgba (255, 255, 255, 0.6f), 2, { 0, 1 });
}

BiasMatrix::BiasMatrix()
{
    setInterceptsMouseClicks (false, false);
}

void BiasMatrix::setState (bool isOn, float l1, float l2, float r1, float r2)
{
    auto row = [] (float v) { return 2 - juce::jlimit (-2, 2, (int) std::floor (v + 0.5f)); };
    const std::array<int, 4> rows { row (l1), row (l2), row (r1), row (r2) };
    if (isOn == power && rows == activeRows)
        return;
    power = isOn;
    activeRows = rows;
    repaint();
}

void BiasMatrix::paint (juce::Graphics& g)
{
    const float columnX[] { 3, 19, 61, 77 };
    for (int col = 0; col < 4; ++col)
        for (int r = 0; r < 5; ++r)
        {
            const auto led = Rectangle<float> (glowMargin + columnX[col], glowMargin + (float) r * 18.0f, 10, 10);
            const auto shape = circle (led);
            if (power && activeRows[(size_t) col] == r)
            {
                CssDraw::boxShadow (g, shape, rgba (239, 68, 68, 0.95f), 9, {});
                g.setGradientFill (CssDraw::radial (led, 0.35f, 0.30f, { { 0.0f, Colour (0xfffca5a5) }, { 0.48f, Colour (0xffef4444) }, { 1.0f, Colour (0xff991b1b) } }));
                g.fillPath (shape);
            }
            else
            {
                g.setGradientFill (CssDraw::radial (led, 0.35f, 0.30f, { { 0.0f, Colour (0xffb4b8bf) }, { 0.55f, Colour (0xff73777f) }, { 1.0f, Colour (0xff40434a) } }));
                g.fillPath (shape);
                CssDraw::insetShadow (g, shape, rgba (255, 255, 255, 0.35f), 1, { 0, 1 });
            }
            drawBorder (g, led, rgba (0, 0, 0, 0.8f));
        }
}

JewelLamp::JewelLamp()
{
    setInterceptsMouseClicks (false, false);
}

void JewelLamp::setActive (bool a)
{
    if (a == active)
        return;
    active = a;
    repaint();
}

void JewelLamp::paint (juce::Graphics& g)
{
    const auto lens = Rectangle<float> (glowMargin, glowMargin, 30, 30);
    const auto shape = circle (lens);

    if (active)
    {
        CssDraw::boxShadow (g, shape, rgba (14, 165, 233, 0.9f), 8, {});
        CssDraw::boxShadow (g, shape, rgba (56, 189, 248, 0.85f), 22, {});
        g.setGradientFill (CssDraw::radial (lens, 0.38f, 0.35f, { { 0.0f, Colour (0xffe0f2fe) }, { 0.28f, Colour (0xff38bdf8) }, { 0.62f, Colour (0xff0284c7) }, { 1.0f, Colour (0xff1e3a8a) } }));
        g.fillPath (shape);
        CssDraw::insetShadow (g, shape, rgba (255, 255, 255, 0.8f), 4, { 0, 1 });
    }
    else
    {
        g.setGradientFill (CssDraw::radial (lens, 0.38f, 0.35f, { { 0.0f, Colour (0xff1e3a5f) }, { 0.7f, Colour (0xff0f172a) }, { 1.0f, Colour (0xff090d16) } }));
        g.fillPath (shape);
        CssDraw::insetShadow (g, shape, rgba (0, 0, 0, 0.8f), 4, { 0, 2 });
    }
    drawBorder (g, lens, Palette::blue950.withAlpha (0.8f));
}
