#include "HeaderBar.h"
#include "FaceplateFonts.h"
#include "Palette.h"
#include "Presets.h"

using juce::Rectangle;

namespace
{
    juce::Path lucide (const char* svgPathData)
    {
        return juce::Drawable::parseSVGPath (svgPathData);
    }

    void drawIcon (juce::Graphics& g, const juce::Path& icon24, Rectangle<float> box, juce::Colour colour)
    {
        const float k = box.getWidth() / 24.0f;
        g.setColour (colour);
        g.strokePath (icon24, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                      juce::AffineTransform::scale (k).translated (box.getX(), box.getY()));
    }

    const juce::Path& chevronLeft()  { static auto p = lucide ("m15 18-6-6 6-6"); return p; }
    const juce::Path& chevronRight() { static auto p = lucide ("m9 18 6-6-6-6"); return p; }
    const juce::Path& chevronDown()  { static auto p = lucide ("m6 9 6 6 6-6"); return p; }
    const juce::Path& rotateCcw()
    {
        static auto p = [] { auto a = lucide ("M3 12a9 9 0 1 0 9-9 9.75 9.75 0 0 0-6.74 2.74L3 8"); a.addPath (lucide ("M3 3v5h5")); return a; }();
        return p;
    }
    const juce::Path& link2()
    {
        static auto p = [] { auto a = lucide ("M9 17H7A5 5 0 0 1 7 7h2"); a.addPath (lucide ("M15 7h2a5 5 0 1 1 0 10h-2")); a.addPath (lucide ("M8 12h8")); return a; }();
        return p;
    }

    void roundedBox (juce::Graphics& g, Rectangle<float> box, juce::Colour fill, juce::Colour border)
    {
        g.setColour (fill);
        g.fillRoundedRectangle (box, 4);
        g.setColour (border);
        g.drawRoundedRectangle (box.reduced (0.5f), 3.5f, 1);
    }

    float textWidth (const juce::String& s) { return juce::GlyphArrangement::getStringWidth (FaceplateFonts::dmSansRegular (12), s); }
}

class HeaderBar::Look : public juce::LookAndFeel_V4
{
public:
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = Rectangle<float> (0, 0, (float) w, (float) h);
        roundedBox (g, r, Palette::controlBackground, box.isMouseOver (true) ? Palette::neutral600 : Palette::neutral800);
        drawIcon (g, chevronDown(), Rectangle<float> (14, 14).withCentre ({ (float) w - 8 - 7, (float) h / 2 }), Palette::neutral400);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return FaceplateFonts::dmSansRegular (12); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (11, 1, box.getWidth() - 11 - 28, box.getHeight() - 2);
        label.setBorderSize ({});
        label.setFont (getComboBoxFont (box));
    }

    juce::Font getPopupMenuFont() override { return FaceplateFonts::dmSansRegular (12); }

    void drawPopupMenuBackground (juce::Graphics& g, int, int) override { g.fillAll (Palette::neutral950); }

    void drawPopupMenuSectionHeader (juce::Graphics& g, const Rectangle<int>& area, const juce::String& name) override
    {
        g.fillAll (Palette::neutral900);
        g.setColour (Palette::neutral400);
        g.setFont (FaceplateFonts::dmSansMedium (12));
        g.drawText (name, area.withTrimmedLeft (10), juce::Justification::centredLeft);
    }

    void drawPopupMenuItem (juce::Graphics& g, const Rectangle<int>& area, bool, bool, bool isHighlighted, bool isTicked, bool,
                            const juce::String& text, const juce::String&, const juce::Drawable*, const juce::Colour*) override
    {
        if (isHighlighted || isTicked)
            g.fillAll (isHighlighted ? Palette::neutral800 : Palette::neutral900);
        g.setColour (Palette::neutral100);
        g.setFont (getPopupMenuFont());
        g.drawText (text, area.withTrimmedLeft (20), juce::Justification::centredLeft);
    }
};

class HeaderBar::Button : public juce::Button
{
public:
    enum class Style { arrow, plain, toggle };

    Button (Style s, const juce::Path* i, juce::String t) : juce::Button (t), style (s), icon (i), label (std::move (t))
    {
        setWantsKeyboardFocus (false);
        setMouseClickGrabsKeyboardFocus (false);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void setLabel (juce::String t) { if (t != label) { label = std::move (t); repaint(); } }
    void setOn (bool o) { if (o != on) { on = o; repaint(); } }

    int preferredWidth() const { return juce::roundToInt (2 + 20 + (icon != nullptr ? 18.0f : 0.0f) + textWidth (label)); }

    void paintButton (juce::Graphics& g, bool hover, bool) override
    {
        const auto r = getLocalBounds().toFloat();

        if (style == Style::arrow)
        {
            if (hover)
            {
                g.setColour (Palette::neutral800);
                g.fillRoundedRectangle (r, 4);
            }
            drawIcon (g, *icon, Rectangle<float> (14, 14).withCentre (r.getCentre()), hover ? Palette::neutral100 : Palette::neutral400);
            return;
        }

        juce::Colour fill = Palette::controlBackground, border = Palette::neutral800, ink = Palette::neutral300;
        if (style == Style::plain && hover) { border = Palette::neutral600; ink = juce::Colours::white; }
        if (style == Style::toggle)
        {
            if (on) { fill = Palette::neutral800.withAlpha (0.9f); border = Palette::neutral600; ink = Palette::neutral100; }
            else    { ink = hover ? Palette::neutral200 : Palette::neutral400; }
        }
        roundedBox (g, r, fill, border);

        float x = 11;
        if (icon != nullptr)
        {
            drawIcon (g, *icon, Rectangle<float> (x, r.getCentreY() - 6, 12, 12), ink);
            x += 18;
        }
        g.setColour (ink);
        g.setFont (FaceplateFonts::dmSansRegular (12));
        g.drawText (label, Rectangle<float> (x, 0, r.getWidth() - x, r.getHeight()), juce::Justification::centredLeft, false);
    }

private:
    Style style;
    const juce::Path* icon;
    juce::String label;
    bool on = false;
};

HeaderBar::HeaderBar() : look (std::make_unique<Look>())
{
    using S = Button::Style;
    prev = std::make_unique<Button> (S::arrow, &chevronLeft(), "");
    next = std::make_unique<Button> (S::arrow, &chevronRight(), "");
    reset = std::make_unique<Button> (S::plain, &rotateCcw(), "Reset");
    link = std::make_unique<Button> (S::toggle, &link2(), "L/R Linked");
    autoPad = std::make_unique<Button> (S::toggle, nullptr, "Level Match");

    prev->setTooltip ("Previous Preset");
    next->setTooltip ("Next Preset");
    reset->setTooltip ("Reset all controls to default");
    link->setTooltip ("Link L/M and R/S channels together or unlink for independent M/S control");
    autoPad->setTooltip ("Keep the output level steady while you change the drive: Output Att follows Input Gain");

    prev->onClick = [this] { stepPreset (-1); };
    next->onClick = [this] { stepPreset (+1); };
    reset->onClick = [this] { if (onReset) onReset(); };
    link->onClick = [this] { if (onToggleChannelLink) onToggleChannelLink(); };
    autoPad->onClick = [this] { if (onToggleAutoPad) onToggleAutoPad(); };

    for (auto* b : { prev.get(), next.get(), reset.get(), link.get(), autoPad.get() })
        addAndMakeVisible (*b);

    juce::String lastCategory;
    for (int i : presetDropdownOrder())
    {
        const auto& p = sorenPresets[(size_t) i];
        if (lastCategory != p.category)
            presets.addSectionHeading (lastCategory = p.category);
        presets.addItem (p.name, i + 1);
    }
    presets.setTextWhenNothingSelected ("Select Preset...");
    presets.onChange = [this] { if (presets.getSelectedId() > 0 && onApplyPreset) onApplyPreset (presets.getSelectedId() - 1); };

    size.addItem ("50%", 50);
    size.addItem ("75%", 75);
    size.addItem ("100%", 100);
    size.onChange = [this] { if (onScaleChange) onScaleChange ((float) size.getSelectedId() / 100.0f); };

    for (auto* box : { &presets, &size })
    {
        box->setLookAndFeel (look.get());
        box->setColour (juce::ComboBox::textColourId, Palette::neutral200);
        box->setWantsKeyboardFocus (false);
        box->setMouseClickGrabsKeyboardFocus (false);
        box->setMouseCursor (juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible (*box);
    }

    setSize (width, height);
}

HeaderBar::~HeaderBar()
{
    presets.setLookAndFeel (nullptr);
    size.setLookAndFeel (nullptr);
}

void HeaderBar::stepPreset (int direction)
{
    const auto order = presetDropdownOrder();
    const int n = (int) order.size();
    int pos = -1;
    for (int i = 0; i < n; ++i)
        if (order[(size_t) i] == activePreset)
            pos = i;

    const int newPos = direction < 0 ? (pos <= 0 ? n - 1 : pos - 1)
                                     : (pos >= n - 1 ? 0 : pos + 1);
    if (onApplyPreset)
        onApplyPreset (order[(size_t) newPos]);
}

void HeaderBar::setState (int activePresetIndex, bool channelLink, bool autoPadOn, float uiScale)
{
    activePreset = activePresetIndex;
    presets.setSelectedId (activePresetIndex + 1, juce::dontSendNotification);
    size.setSelectedId (juce::roundToInt (uiScale * 100), juce::dontSendNotification);

    link->setOn (channelLink);
    link->setLabel (channelLink ? "L/R Linked" : "Dual Mono");
    autoPad->setOn (autoPadOn);
    resized();
}

void HeaderBar::resized()
{
    prev->setBounds (16, 13, 22, 22);
    next->setBounds (38, 13, 22, 22);
    presets.setBounds (69, 9, 262, 30);
    reset->setBounds (341, 9, reset->preferredWidth(), 30);

    int right = width - 12;
    size.setBounds (right - 72, 9, 72, 30);
    right -= 72 + 8;
    autoPad->setBounds (right - autoPad->preferredWidth(), 9, autoPad->preferredWidth(), 30);
    right -= autoPad->preferredWidth() + 8;
    link->setBounds (right - link->preferredWidth(), 9, link->preferredWidth(), 30);
}

void HeaderBar::paint (juce::Graphics& g)
{
    roundedBox (g, getLocalBounds().toFloat(), Palette::headerBackground, Palette::neutral800.withAlpha (0.8f));
    roundedBox (g, { 13, 10, 50, 28 }, Palette::controlBackground, Palette::neutral800);
}
