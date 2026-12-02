#include "RackFaceplate.h"
#include "FaceplateFonts.h"
#include "Palette.h"
#include "SorenDSP.h"

using juce::Colour;
using juce::Rectangle;

namespace
{
    constexpr float shift = -8;

    Colour rgba (int r, int g, int b, float a) { return Colour ((juce::uint8) r, (juce::uint8) g, (juce::uint8) b, a); }

    void text (juce::Graphics& g, const juce::String& s, const juce::Font& font, Rectangle<float> box, Colour colour,
               juce::Justification just = juce::Justification::centred)
    {
        g.setFont (font);
        g.setColour (colour);
        const auto wide = just == juce::Justification::centredLeft ? box.withWidth (box.getWidth() + 60)
                                                                   : box.withSizeKeepingCentre (box.getWidth() + 60, box.getHeight());
        g.drawText (s, wide, just, false);
    }

    juce::Font labelFont (float px) { return FaceplateFonts::dmSansMedium (px, px * 0.025f); }

    std::vector<RadialMark> xOverMarks()
    {
        return { { -95, "70", {}, {}, true, 70 }, { -57, "100", {}, {}, true, 100 }, { -19, "150", {}, {}, true, 150 },
                 { 19, "220", {}, {}, true, 220 }, { 57, "330", {}, {}, true, 330 }, { 95, "470", {}, {}, true, 470 } };
    }
    std::vector<KnobOption> xOverOptions()
    {
        return { { 70, "70 Hz" }, { 100, "100 Hz" }, { 150, "150 Hz" }, { 220, "220 Hz" }, { 330, "330 Hz" }, { 470, "470 Hz" } };
    }
    std::vector<RadialMark> modeMarks()
    {
        using I = RadialMark::Icon;
        return { { -100, "Flat", I::none, {}, true, 0 }, { -60, {}, I::HP, {}, true, 1 }, { -20, {}, I::LP, {}, true, 2 },
                 { 20, {}, I::BAND_PASS, {}, true, 3 }, { 60, {}, I::BAND_REJECT, {}, true, 4 }, { 100, {}, I::WIDE_MID, "fx3", true, 5 } };
    }
    std::vector<KnobOption> modeOptions()
    {
        return { { 0, "Flat" }, { 1, "HP (High-Pass)" }, { 2, "LP (Low-Pass)" }, { 3, "Band-Pass" }, { 4, "Band-Reject" }, { 5, "Wide Mid (fx3)" } };
    }
    std::vector<RadialMark> inputGainMarks()
    {
        std::vector<RadialMark> marks;
        for (int i = -1; i <= 21; ++i)
        {
            const double val = i * 0.5;
            const bool isInt = i % 2 == 0;
            marks.push_back ({ (float) (-130 + val * 26), isInt ? jsNumber (val) : juce::String(), {}, {}, isInt, val, isInt && (i / 2) % 2 != 0 });
        }
        return marks;
    }
    std::vector<RadialMark> outputAttMarks()
    {
        std::vector<RadialMark> marks;
        for (int i = -1; i <= 21; ++i)
        {
            const double mag = i * 0.5;
            const double val = mag == 0 ? 0.0 : -mag;
            const bool isInt = i % 2 == 0;
            marks.push_back ({ (float) (-130 + mag * 26), isInt ? jsNumber (val) : juce::String(), {}, {}, isInt, val, isInt && (i / 2) % 2 != 0 });
        }
        return marks;
    }
    std::vector<RadialMark> symmetryMarks()
    {
        using I = RadialMark::Icon;
        return { { -105, {}, I::CIRCLE_OPEN, {}, true, 0 }, { -70 }, { -35 }, { 0, {}, I::CIRCLE_DETENT, {}, true, 50 },
                 { 35 }, { 70 }, { 105, {}, I::CIRCLE_SOLID, {}, true, 100 } };
    }
    std::vector<RadialMark> xFadeMarks()
    {
        return { { -135, "Dry", {}, {}, true, 0 }, { -108, "-20", {}, {}, true, 10, true }, { -81, "-14", {}, {}, true, 20, true },
                 { -54, "-10", {}, {}, true, 30, true }, { -27, "-8", {}, {}, true, 40, true }, { 0, "-6", {}, {}, true, 50 },
                 { 27, "-4.5", {}, {}, true, 60, true }, { 54, "-3", {}, {}, true, 70, true }, { 81, "-2", {}, {}, true, 80, true },
                 { 108, "-1", {}, {}, true, 90, true }, { 135, "Wet", {}, {}, true, 100 } };
    }

    juce::String fixed1 (double v) { return juce::String (v + 0.0, 1); }

    const Rectangle<float> mainsOnLabel { 1238.4f + shift, 27, 5.1f, 15 };
    const Rectangle<float> mainsOffLabel { 1236 + shift, 102, 10, 13 };
}

RackFaceplate::RackFaceplate (WebParameters& p) : params (p)
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);

    auto withReadout = [this] (HardwareKnob& knob)
    {
        knob.onReadoutChange = [this, &knob] (const juce::String& t)
        {
            const auto old = readoutKnob;
            readout = t;
            readoutKnob = knob.getBounds().toFloat().reduced (HardwareKnob::labelMargin);
            repaint (old.withTrimmedTop (-24).toNearestIntEdges());
            repaint (readoutKnob.withTrimmedTop (-24).toNearestIntEdges());
        };
        knob.onDragStart = [this] { params.beginDrag(); };
        knob.onDragEnd = [this] { params.endDrag(); };
    };

    for (char ch : { 'L', 'R' })
    {
        const float dy = ch == 'L' ? 0.0f : 106.0f;
        const juce::String r = ch == 'L' ? "" : "R";

        HardwareKnob::Config xOverCfg;
        xOverCfg.marks = xOverMarks();
        xOverCfg.options = xOverOptions();
        xOverCfg.angleMin = -95; xOverCfg.angleMax = 95; xOverCfg.size = 50; xOverCfg.defaultValue = 150;
        xOverCfg.formatTooltip = [this, r] (double v)
        {
            const bool wide = params.index ((r.isEmpty() || params.isOn ("channelLink") ? "filterMode" : "filterModeR")) == 5;
            const double mult = params.number (r.isEmpty() || params.isOn ("channelLink") ? "xOverMultiplier" : "xOverMultiplierR");
            return jsNumber (wide ? v * 3 : v * mult) + " Hz";
        };
        auto xOver = makeKnob (xOverCfg, 114, 42.3f + dy);
        xOver->onChange = [this, ch] (double v) { updateChannel (ch, { .xOverFreq = v }); };

        HardwareKnob::Config modeCfg;
        modeCfg.marks = modeMarks();
        modeCfg.options = modeOptions();
        modeCfg.angleMin = -100; modeCfg.angleMax = 100; modeCfg.size = 50; modeCfg.defaultValue = 0;
        auto mode = makeKnob (modeCfg, 216, 42.3f + dy);
        mode->onChange = [this, ch] (double v) { updateChannel (ch, { .filterMode = v }); };

        HardwareKnob::Config inCfg;
        inCfg.marks = inputGainMarks();
        inCfg.min = -0.5; inCfg.max = 10.5; inCfg.step = 0.5; inCfg.defaultValue = 0;
        inCfg.angleMin = -143; inCfg.angleMax = 143; inCfg.size = 54;
        inCfg.formatTooltip = [this, r] (double v)
        {
            const double total = v + params.number (r.isEmpty() || params.isOn ("channelLink") ? "inputRange" : "inputRangeR");
            return (total >= 0 ? "+" : "") + fixed1 (total) + " dB";
        };
        auto inGain = makeKnob (inCfg, 342, 40.3f + dy);
        inGain->onChange = [this, ch] (double v) { updateChannel (ch, { .inputGain = v }); };

        HardwareKnob::Config outCfg;
        outCfg.marks = outputAttMarks();
        outCfg.min = -10.5; outCfg.max = 0.5; outCfg.step = 0.5; outCfg.defaultValue = 0; outCfg.invertDirection = true;
        outCfg.angleMin = -143; outCfg.angleMax = 143; outCfg.size = 54;
        outCfg.formatTooltip = [this, r] (double v)
        {
            return fixed1 (v + params.number (r.isEmpty() || params.isOn ("channelLink") ? "outputRange" : "outputRangeR")) + " dB";
        };
        auto outAtt = makeKnob (outCfg, 480, 40.3f + dy);
        outAtt->onChange = [this, ch] (double v)
        {
            params.setNumber ("autoPad", 0);
            updateChannel (ch, { .outputAtten = v });
        };

        HardwareKnob::Config symCfg;
        symCfg.marks = symmetryMarks();
        symCfg.min = 0; symCfg.max = 100; symCfg.step = 1; symCfg.defaultValue = 50; symCfg.centerDetent = true;
        symCfg.angleMin = -105; symCfg.angleMax = 105; symCfg.size = 52;
        symCfg.formatTooltip = [] (double v) { return jsNumber (v) + "%"; };
        auto sym = makeKnob (symCfg, 594, 41.3f + dy);
        sym->onChange = [this, ch] (double v) { updateChannel (ch, { .symmetry = v }); };

        for (auto* k : { xOver.get(), mode.get(), inGain.get(), outAtt.get(), sym.get() })
            withReadout (*k);

        auto mult = makeToggle ({ { 10, "x10" }, { 1, "x1" } }, HardwareToggle::LabelPlacement::vertical, 87, 66 + dy);
        mult->onChange = [this, ch] (double v) { updateChannel (ch, { .xOverMultiplier = v }); };

        auto inRange = makeToggle ({ { 20, "+20" }, { 10, "+10" }, { 0, "0" } }, HardwareToggle::LabelPlacement::vertical, 330, 77.3f + dy);
        inRange->onChange = [this, ch] (double v) { updateChannel (ch, { .inputRange = v }); };

        auto outRange = makeToggle ({ { -20, "-20" }, { -10, "-10" }, { 0, "0" } }, HardwareToggle::LabelPlacement::vertical, 468, 77.3f + dy);
        outRange->onChange = [this, ch] (double v)
        {
            params.setNumber ("autoPad", 0);
            updateChannel (ch, { .outputRange = v });
        };

        if (ch == 'L')
        {
            xOverL = std::move (xOver); modeL = std::move (mode); inputGainL = std::move (inGain);
            outputAttL = std::move (outAtt); symmetryL = std::move (sym);
            multL = std::move (mult); inRangeL = std::move (inRange); outRangeL = std::move (outRange);
        }
        else
        {
            xOverR = std::move (xOver); modeR = std::move (mode); inputGainR = std::move (inGain);
            outputAttR = std::move (outAtt); symmetryR = std::move (sym);
            multR = std::move (mult); inRangeR = std::move (inRange); outRangeR = std::move (outRange);
        }
    }

    HardwareKnob::Config fadeCfg;
    fadeCfg.marks = xFadeMarks();
    fadeCfg.min = 0; fadeCfg.max = 100; fadeCfg.step = 1; fadeCfg.defaultValue = 100;
    fadeCfg.angleMin = -135; fadeCfg.angleMax = 135; fadeCfg.size = 50;
    fadeCfg.formatTooltip = [] (double v) { return jsNumber (v) + "% Wet"; };
    xFade = makeKnob (fadeCfg, 714 + shift, 105.8f);
    xFade->onChange = [this] (double v) { params.setNumber ("xFade", v); };
    withReadout (*xFade);

    using LP = HardwareToggle::LabelPlacement;
    feedback = makeToggle ({ { 10, "10 dB" }, { 5, "5 dB" }, { 0, "Off" } }, LP::rightMiddle, 860 + shift, 51.5f);
    feedback->onChange = [this] (double v) { params.setNumber ("feedback", v); };
    xform = makeToggle ({ { 0, "Nano" }, { 1, "SiFe" } }, LP::vertical, 929 + shift, 51.5f);
    xform->onChange = [this] (double v) { params.setIndex ("transformer", (int) v); };
    status = makeToggle ({ { 0, "On" }, { 1, "Hard BP" } }, LP::vertical, 1006 + shift, 51.5f);
    status->onChange = [this] (double v) { params.setNumber ("hardBypass", v); };

    mute = makeToggle ({ { 0, "L/M" }, { 1, "Off" }, { 2, "R/S" } }, LP::rightMiddle, 860 + shift, 177.3f);
    mute->onChange = [this] (double v) { params.setNumbers ({ { "muteL", v == 0 ? 1 : 0 }, { "muteR", v == 2 ? 1 : 0 } }); };
    solo = makeToggle ({ { 1, "Filtered" }, { 0, "Off" } }, LP::vertical, 929 + shift, 177.3f);
    solo->onChange = [this] (double v) { params.setNumber ("solo", v); };
    msIn = makeToggle ({ { 1, "Input" }, { 0, "Off" } }, LP::vertical, 986 + shift, 177.3f);
    msIn->onChange = [this] (double v) { params.setNumber ("msIn", v); };
    msOut = makeToggle ({ { 1, "Output" }, { 0, "Off" } }, LP::vertical, 1026 + shift, 177.3f);
    msOut->onChange = [this] (double v) { params.setNumber ("msOut", v); };

    mains = makeToggle ({ { 1, "" }, { 0, "" } }, LP::vertical, 1241 + shift, 46, true);
    mains->onChange = [this] (double) { togglePower(); };

    for (auto* led : { &signalLedL, &signalLedR })
    {
        addAndMakeVisible (*led);
        led->setTopLeftPosition (juce::roundToInt (438 - SignalLed::glowMargin),
                                 juce::roundToInt ((led == &signalLedL ? 48.3f : 154.3f) - SignalLed::glowMargin));
    }
    signalLedL.setTooltip ("L/M Signal (Green: 0.2%, Yellow: 2%, Red: 11%)");
    signalLedR.setTooltip ("R/S Signal (Green: 0.2%, Yellow: 2%, Red: 11%)");

    addAndMakeVisible (biasMatrix);
    biasMatrix.setBounds (juce::roundToInt (1082 + shift - BiasMatrix::glowMargin), juce::roundToInt (134.3f - BiasMatrix::glowMargin),
                          juce::roundToInt (90 + 2 * BiasMatrix::glowMargin), juce::roundToInt (82 + 2 * BiasMatrix::glowMargin));

    addAndMakeVisible (jewelLamp);
    jewelLamp.setBounds (juce::roundToInt (1226 + shift - JewelLamp::glowMargin), juce::roundToInt (201.3f - JewelLamp::glowMargin),
                         juce::roundToInt (30 + 2 * JewelLamp::glowMargin), juce::roundToInt (30 + 2 * JewelLamp::glowMargin));

    setSize (width, height);
    refresh();
}

std::unique_ptr<HardwareKnob> RackFaceplate::makeKnob (HardwareKnob::Config cfg, float x, float y)
{
    auto knob = std::make_unique<HardwareKnob> (std::move (cfg));
    knob->setTopLeftPosition (juce::roundToInt (x - HardwareKnob::labelMargin), juce::roundToInt (y - HardwareKnob::labelMargin));
    addAndMakeVisible (*knob);
    return knob;
}

std::unique_ptr<HardwareToggle> RackFaceplate::makeToggle (std::vector<KnobOption> options, HardwareToggle::LabelPlacement placement,
                                                           float centreX, float top, bool large)
{
    auto toggle = std::make_unique<HardwareToggle> (std::move (options), placement, large);
    toggle->setColumnPosition (centreX, top);
    addAndMakeVisible (*toggle);
    return toggle;
}

void RackFaceplate::refresh()
{
    const bool linked = params.isOn ("channelLink");
    auto pick = [&] (const char* l, const char* r) { return linked ? juce::String (l) : juce::String (r); };

    xOverL->setValue (params.number ("xOverFreq"));
    xOverR->setValue (params.number (pick ("xOverFreq", "xOverFreqR")));
    modeL->setValue (params.index ("filterMode"));
    modeR->setValue (params.index (pick ("filterMode", "filterModeR")));
    inputGainL->setValue (params.number ("inputGain"));
    inputGainR->setValue (params.number (pick ("inputGain", "inputGainR")));
    outputAttL->setValue (params.number ("outputAtten"));
    outputAttR->setValue (params.number (pick ("outputAtten", "outputAttenR")));
    symmetryL->setValue (params.number ("symmetry"));
    symmetryR->setValue (params.number (pick ("symmetry", "symmetryR")));
    xFade->setValue (params.number ("xFade"));

    multL->setValue (params.number ("xOverMultiplier"));
    multR->setValue (params.number (pick ("xOverMultiplier", "xOverMultiplierR")));
    inRangeL->setValue (params.number ("inputRange"));
    inRangeR->setValue (params.number (pick ("inputRange", "inputRangeR")));
    outRangeL->setValue (params.number ("outputRange"));
    outRangeR->setValue (params.number (pick ("outputRange", "outputRangeR")));

    feedback->setValue (params.number ("feedback"));
    xform->setValue (params.index ("transformer"));
    status->setValue (params.number ("hardBypass"));
    mute->setValue (params.isOn ("muteL") ? 0 : params.isOn ("muteR") ? 2 : 1);
    solo->setValue (params.number ("solo"));
    msIn->setValue (params.number ("msIn"));
    msOut->setValue (params.number ("msOut"));

    const bool power = params.isOn ("power");
    mains->setValue (power ? 1 : 0);
    jewelLamp.setActive (power);

    for (auto* k : { xOverL.get(), xOverR.get(), modeL.get(), modeR.get(), inputGainL.get(), inputGainR.get(),
                     outputAttL.get(), outputAttR.get(), symmetryL.get(), symmetryR.get(), xFade.get() })
        k->updateReadout();
}

void RackFaceplate::setMeters (int tubeLedL, int tubeLedR, float biasL1, float biasL2, float biasR1, float biasR2)
{
    signalLedL.setStatus (tubeLedL);
    signalLedR.setStatus (tubeLedR);
    biasMatrix.setState (params.isOn ("power"), biasL1, biasL2, biasR1, biasR2);
}

void RackFaceplate::updateChannel (char channel, const ChannelPatch& patch)
{
    const bool isLinked = params.isOn ("channelLink");
    const bool autoPad = params.isOn ("autoPad");
    std::map<juce::String, double> updates;

    auto setAll = [&] (const juce::String& suffix)
    {
        if (patch.xOverFreq) updates["xOverFreq" + suffix] = *patch.xOverFreq;
        if (patch.xOverMultiplier) updates["xOverMultiplier" + suffix] = *patch.xOverMultiplier;
        if (patch.filterMode) updates["filterMode" + suffix] = *patch.filterMode;
        if (patch.inputGain) updates["inputGain" + suffix] = *patch.inputGain;
        if (patch.inputRange) updates["inputRange" + suffix] = *patch.inputRange;
        if (patch.outputAtten) updates["outputAtten" + suffix] = *patch.outputAtten;
        if (patch.outputRange) updates["outputRange" + suffix] = *patch.outputRange;
        if (patch.symmetry) updates["symmetry" + suffix] = *patch.symmetry;
    };

    if (isLinked || channel == 'L')
    {
        setAll ("");
        if (autoPad && (patch.inputGain || patch.inputRange))
        {
            const auto [range, atten] = SorenDSP::autoPadOutput (patch.inputGain.value_or (params.number ("inputGain"))
                                                        + patch.inputRange.value_or (params.number ("inputRange")));
            updates["outputRange"] = range;
            updates["outputAtten"] = atten;
        }
    }

    if (isLinked)
    {
        setAll ("R");
        if (updates.count ("outputRange")) updates["outputRangeR"] = updates["outputRange"];
        if (updates.count ("outputAtten")) updates["outputAttenR"] = updates["outputAtten"];
    }
    else if (channel == 'R')
    {
        setAll ("R");
        if (autoPad && (patch.inputGain || patch.inputRange))
        {
            const auto [range, atten] = SorenDSP::autoPadOutput (patch.inputGain.value_or (params.number ("inputGainR"))
                                                        + patch.inputRange.value_or (params.number ("inputRangeR")));
            updates["outputRangeR"] = range;
            updates["outputAttenR"] = atten;
        }
    }

    params.setNumbers (updates);
}

void RackFaceplate::togglePower()
{
    params.setNumber ("power", params.isOn ("power") ? 0 : 1);
}

void RackFaceplate::mouseMove (const juce::MouseEvent& e)
{
    lastMouse = e.position;
    const bool overLabel = mainsOnLabel.contains (e.position) || mainsOffLabel.contains (e.position);
    setMouseCursor (overLabel ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void RackFaceplate::mouseUp (const juce::MouseEvent& e)
{
    if (mainsOnLabel.contains (e.position)) params.setNumber ("power", 1);
    if (mainsOffLabel.contains (e.position)) params.setNumber ("power", 0);
}

juce::String RackFaceplate::getTooltip()
{
    if (mainsOnLabel.contains (lastMouse)) return "Mains Power On";
    if (mainsOffLabel.contains (lastMouse)) return "Mains Power Off (Relay Bypass)";
    return {};
}

void RackFaceplate::paintOverChildren (juce::Graphics& g)
{
    if (readout.isEmpty())
        return;

    const auto font = FaceplateFonts::jetBrainsMono (10);
    const float w = juce::GlyphArrangement::getStringWidth (font, readout) + 12 + 2;
    const auto box = Rectangle<float> (w, 21).withCentre ({ readoutKnob.getCentreX(), readoutKnob.getY() - 20 + 10.5f });

    juce::Path shape;
    shape.addRoundedRectangle (box, 4);
    CssDraw::boxShadow (g, shape, rgba (0, 0, 0, 0.1f), 6, { 0, 4 });
    CssDraw::boxShadow (g, shape, rgba (0, 0, 0, 0.1f), 15, { 0, 10 });
    g.setColour (Palette::neutral950.withAlpha (0.95f));
    g.fillPath (shape);
    g.setColour (Palette::neutral700.withAlpha (0.8f));
    g.drawRoundedRectangle (box.reduced (0.5f), 3.5f, 1);
    text (g, readout, font, box, Palette::neutral100);
}

void RackFaceplate::paint (juce::Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    static std::map<float, juce::Image> cache;
    auto& image = cache[scale];

    if (image.isNull())
    {
        image = juce::Image (juce::Image::ARGB, juce::roundToInt (width * scale), juce::roundToInt (height * scale), true);
        juce::Graphics ig (image);
        ig.addTransform (juce::AffineTransform::scale (scale));
        const auto plate = Rectangle<float> (0, 0, (float) width, (float) height);

        juce::Path outline;
        outline.addRoundedRectangle (plate, 3);
        ig.reduceClipRegion (outline);

        const auto surface = Rectangle<float> (0, 3, (float) width, 257.25f);
        ig.setGradientFill (CssDraw::linear (surface, { 0.5f, 0 }, { 0.5f, 1 },
            { { 0.0f, Colour (0xff1b1d21) }, { 0.14f, Colour (0xff131518) }, { 0.72f, Colour (0xff101215) }, { 1.0f, Colour (0xff0c0d10) } }));
        ig.fillRect (surface);
        for (float y = surface.getBottom(); y > surface.getY(); y -= 2)
        {
            ig.setColour (rgba (255, 255, 255, 0.018f));
            ig.fillRect (Rectangle<float> (0, y - 1, (float) width, 1).getIntersection (surface));
            ig.setColour (rgba (0, 0, 0, 0.14f));
            ig.fillRect (Rectangle<float> (0, y - 2, (float) width, 1).getIntersection (surface));
        }

        ig.setGradientFill (CssDraw::linear ({ 0, 0, (float) width, 3 }, { 0, 0.5f }, { 1, 0.5f },
            { { 0.0f, Palette::neutral600.withAlpha (0.5f) }, { 0.5f, Palette::neutral400.withAlpha (0.5f) }, { 1.0f, Palette::neutral600.withAlpha (0.5f) } }));
        ig.fillRect (Rectangle<float> (0, 0, (float) width, 3));
        ig.setGradientFill (CssDraw::linear ({ 0, 260.25f, (float) width, 2 }, { 0, 0.5f }, { 1, 0.5f },
            { { 0.0f, Palette::neutral800.withAlpha (0.6f) }, { 0.5f, Palette::neutral600.withAlpha (0.6f) }, { 1.0f, Palette::neutral800.withAlpha (0.6f) } }));
        ig.fillRect (Rectangle<float> (0, 260.25f, (float) width, 2));

        constexpr float earWidth = 24;
        for (bool left : { true, false })
        {
            const auto ear = Rectangle<float> (left ? 0.0f : (float) width - earWidth, 0, earWidth, (float) height);
            ig.setGradientFill (CssDraw::linear (ear, { 0.5f, 0 }, { 0.5f, 1 },
                { { 0.0f, Colour (0xff17181b) }, { 1.0f, Colour (0xff08090b) } }));
            ig.fillRect (ear);
            for (float x = ear.getX() + 2; x < ear.getRight() - 1; x += 4)
            {
                ig.setColour (rgba (0, 0, 0, 0.75f));
                ig.fillRect (Rectangle<float> (x, 0, 1.5f, (float) height));
                ig.setColour (rgba (255, 255, 255, 0.05f));
                ig.fillRect (Rectangle<float> (x + 1.5f, 0, 1, (float) height));
            }

            const float seam = left ? ear.getRight() : ear.getX();
            ig.setColour (rgba (0, 0, 0, 0.9f));
            ig.fillRect (Rectangle<float> (left ? seam - 1 : seam, 0, 1, (float) height));
            ig.setGradientFill (CssDraw::linear ({ left ? seam : seam - 6, 0, 6, (float) height }, { left ? 0.0f : 1.0f, 0.5f }, { left ? 1.0f : 0.0f, 0.5f },
                { { 0.0f, rgba (0, 0, 0, 0.55f) }, { 1.0f, rgba (0, 0, 0, 0) } }));
            ig.fillRect (Rectangle<float> (left ? seam : seam - 6, 0, 6, (float) height));
            ig.setColour (rgba (255, 255, 255, 0.07f));
            ig.fillRect (Rectangle<float> (left ? seam : seam - 1, 0, 1, (float) height));

            for (float y : { 21.0f, 213.0f })
            {
                juce::Path slot;
                slot.addRoundedRectangle (Rectangle<float> (12, 28).withCentre ({ ear.getCentreX(), y + 14 }), 6);
                ig.setColour (Palette::pageBackground);
                ig.fillPath (slot);
                CssDraw::insetShadow (ig, slot, rgba (0, 0, 0, 0.95f), 4, { 0, 2 });
                ig.setColour (Palette::neutral700.withAlpha (0.5f));
                ig.strokePath (slot, juce::PathStrokeType (1));
            }
        }

        for (auto pos : { juce::Point<float> (40, 27), { 40, 220.3f }, { 1284 + shift, 27 }, { 1284 + shift, 220.3f } })
            CssDraw::rackScrew (ig, pos, false);
        CssDraw::rackScrew (ig, { 694 + shift, 226.3f }, true);
        CssDraw::rackScrew (ig, { 1121 + shift, 226.3f }, true);

        for (float x : { 741.0f, 771.0f })
            CssDraw::brassTrimScrew (ig, { x + shift, 217.3f });
        for (float x : { 1085.0f, 1101.0f, 1143.0f, 1159.0f })
            CssDraw::brassTrimScrew (ig, { x + shift, 227.3f });

        {
            const auto bezel = Rectangle<float> (1221 + shift, 196.3f, 40, 40);
            juce::Path shape;
            shape.addEllipse (bezel);
            CssDraw::boxShadow (ig, shape, rgba (0, 0, 0, 0.85f), 5, { 0, 2 });
            ig.setGradientFill (CssDraw::radial (bezel, 0.35f, 0.30f, { { 0.0f, Colour (0xff272a30) }, { 1.0f, Colour (0xff0d0e11) } }));
            ig.fillPath (shape);
            CssDraw::insetShadow (ig, shape, rgba (0, 0, 0, 0.95f), 4, { 0, 2 });
            ig.setColour (Palette::neutral800);
            ig.drawEllipse (bezel.reduced (0.5f), 1);
        }

        const auto n200 = Palette::neutral200;
        const auto n300 = Palette::neutral300;
        for (auto [s, x] : { std::pair { "X-Over", 110.0f }, { "Mode", 212.0f } })
            text (ig, s, labelFont (11.5f), { x, 19, 102, 17.25f }, n200);
        text (ig, "Input Gain", labelFont (11.5f), { 330, 19, 122, 17.25f }, n200);
        text (ig, "Output Att", labelFont (11.5f), { 468, 19, 122, 17.25f }, n200);
        text (ig, "Symmetry", labelFont (11.5f), { 590, 19, 104, 17.25f }, n200);
        text (ig, "L/M", labelFont (11), { 76.4f, 41.5f, 21.1f, 16.5f }, n200);
        text (ig, "R/S", labelFont (11), { 77.8f, 147.5f, 18.5f, 16.5f }, n200);

        text (ig, "X-Fade", labelFont (11), { 741.2f + shift, 87.3f, 39.7f, 16.5f }, n200);
        text (ig, "Gain", FaceplateFonts::dmSansMedium (9.5f), { 750.6f + shift, 203.8f, 20.7f, 9.5f }, n300);
        text (ig, "L", FaceplateFonts::dmSansMedium (9), { 743.6f + shift, 231.3f, 4.9f, 9 }, n300);
        text (ig, "R", FaceplateFonts::dmSansMedium (9), { 773.3f + shift, 231.3f, 5.5f, 9 }, n300);

        for (auto [s, x, y, w] : { std::tuple { "Feedback", 833.5f, 27.0f, 53.0f }, { "X-form", 909.4f, 27.0f, 39.2f },
                                   { "Status", 988.3f, 27.0f, 35.5f }, { "Mute", 846.2f, 152.8f, 27.7f },
                                   { "Solo", 917.3f, 152.8f, 23.5f }, { "MS On", 988.5f, 152.8f, 34.9f } })
            text (ig, s, labelFont (11), { x + shift, y, w, 16.5f }, n200);

        const auto white97 = Palette::neutral100;
        auto word = [&] (const char* s, float px, float x, float y, float w, float h)
        {
            text (ig, s, FaceplateFonts::cormorantBold (px, 0.96f), { x + shift, y, w, h }, white97, juce::Justification::centredLeft);
        };
        word ("M", 21, 1069, 27, 19, 21);
        word ("ANI", 15.5f, 1088, 31.5f, 30.7f, 15.5f);
        word ("S", 21, 1126.7f, 27, 11.8f, 21);
        word ("OREN", 15.5f, 1138.5f, 31.5f, 46.5f, 15.5f);

        text (ig, "L", labelFont (11), { 1082 + shift, 109.8f, 32, 16.5f }, n200);
        text (ig, "Bias", labelFont (11), { 1114 + shift, 109.8f, 26, 16.5f }, n200);
        text (ig, "R", labelFont (11), { 1140 + shift, 109.8f, 32, 16.5f }, n200);
        for (auto [s, y] : { std::pair { "+1", 152.3f }, { "0", 170.3f }, { "-1", 188.3f } })
            text (ig, s, FaceplateFonts::dmSansMedium (9.5f, 0, true), { 1114 + shift, y, 26, 10 }, n300);

        text (ig, "I", FaceplateFonts::cormorantBold (15), mainsOnLabel, Palette::neutral100);
        text (ig, "O", FaceplateFonts::cormorantBold (13), mainsOffLabel, Palette::neutral200);
    }

    g.drawImage (image, getLocalBounds().toFloat());
}
