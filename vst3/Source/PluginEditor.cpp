#include "PluginEditor.h"
#include "Palette.h"
#include "Presets.h"

ManiSorenEditor::ManiSorenEditor (ManiSorenProcessor& p)
    : AudioProcessorEditor (p), maniProcessor (p), params (p.parameters), faceplate (params)
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);

    page.setBounds (0, 0, designWidth, designHeight);
    page.addAndMakeVisible (header);
    page.addAndMakeVisible (faceplate);
    faceplate.setTopLeftPosition (0, faceplateTop);
    addAndMakeVisible (page);

    header.onApplyPreset = [this] (int i) { applyPreset (i); };
    header.onReset = [this] { resetDefaults(); };
    header.onToggleChannelLink = [this] { toggleChannelLink(); };
    header.onToggleAutoPad = [this] { toggleAutoPad(); };
    header.onScaleChange = [this] (float s) { setScale (s); };

    for (auto* param : p.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            attachments.push_back (std::make_unique<juce::ParameterAttachment> (*ranged, [this] (float) { refresh(); }));

    setScale (p.getUiScale());
    refresh();
    startTimerHz (30);
}

ManiSorenEditor::~ManiSorenEditor()
{
    stopTimer();
}

void ManiSorenEditor::setScale (float scale)
{
    maniProcessor.setUiScale (scale);
    page.setTransform (juce::AffineTransform::scale (scale));
    setSize (juce::roundToInt (designWidth * scale), juce::roundToInt (designHeight * scale));
    refresh();
}

void ManiSorenEditor::refresh()
{
    faceplate.refresh();
    header.setState (maniProcessor.activePresetIndex, params.isOn ("channelLink"), params.isOn ("autoPad"), maniProcessor.getUiScale());
}

void ManiSorenEditor::timerCallback()
{
    faceplate.setMeters (maniProcessor.tubeLedL, maniProcessor.tubeLedR,
                         maniProcessor.biasL1, maniProcessor.biasL2, maniProcessor.biasR1, maniProcessor.biasR2);
}

void ManiSorenEditor::applyPreset (int index)
{
    maniProcessor.activePresetIndex = index;
    const auto& p = sorenPresets[(size_t) index];

    const auto rowR = p.rowR.value_or (SorenPreset::Row { p.inputGain, p.inputRange, p.symmetry });
    std::map<juce::String, double> u {
        { "filterMode", p.filterMode }, { "inputGain", p.inputGain }, { "inputRange", p.inputRange },
        { "symmetry", p.symmetry }, { "feedback", p.feedback },
        { "xFade", p.xFade }, { "msIn", p.msIn }, { "msOut", p.msOut },
        { "solo", p.solo }, { "hardBypass", p.hardBypass }, { "autoPad", p.output ? 0 : 1 },
        { "channelLink", p.rowR ? 0 : 1 },
        { "xOverFreqR", p.xOverFreq != 0 ? p.xOverFreq : params.number ("xOverFreq") },
        { "xOverMultiplierR", p.xOverMultiplier != 0 ? p.xOverMultiplier : params.number ("xOverMultiplier") },
        { "filterModeR", p.filterMode }, { "inputGainR", rowR.inputGain }, { "inputRangeR", rowR.inputRange },
        { "symmetryR", rowR.symmetry },
    };
    const auto [range, atten] = p.output ? std::pair (p.output->range, p.output->atten)
                                         : SorenDSP::autoPadOutput (p.inputGain + p.inputRange);
    const auto [rangeR, attenR] = p.outputR ? std::pair (p.outputR->range, p.outputR->atten)
                                : p.output  ? std::pair (p.output->range, p.output->atten)
                                            : SorenDSP::autoPadOutput (rowR.inputGain + rowR.inputRange);
    u["outputRange"] = range;
    u["outputAtten"] = atten;
    u["outputRangeR"] = rangeR;
    u["outputAttenR"] = attenR;
    if (p.xOverFreq != 0) u["xOverFreq"] = p.xOverFreq;
    if (p.xOverMultiplier != 0) u["xOverMultiplier"] = p.xOverMultiplier;

    params.setNumbers (u);
    params.setIndex ("transformer", p.transformer);
    refresh();
}

void ManiSorenEditor::resetDefaults()
{
    maniProcessor.resetDspRequested = true;
    maniProcessor.activePresetIndex = -1;
    for (auto* param : maniProcessor.getParameters())
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->getDefaultValue());
        param->endChangeGesture();
    }
    refresh();
}

void ManiSorenEditor::toggleChannelLink()
{
    if (params.isOn ("channelLink"))
    {
        params.setNumber ("channelLink", 0);
        return;
    }
    params.setNumbers ({
        { "channelLink", 1 },
        { "xOverFreqR", params.number ("xOverFreq") }, { "xOverMultiplierR", params.number ("xOverMultiplier") },
        { "filterModeR", params.index ("filterMode") }, { "inputGainR", params.number ("inputGain") },
        { "inputRangeR", params.number ("inputRange") }, { "outputAttenR", params.number ("outputAtten") },
        { "outputRangeR", params.number ("outputRange") }, { "symmetryR", params.number ("symmetry") },
    });
}

void ManiSorenEditor::toggleAutoPad()
{
    const bool nextAutoPad = ! params.isOn ("autoPad");
    std::map<juce::String, double> u { { "autoPad", nextAutoPad ? 1 : 0 } };

    if (nextAutoPad)
    {
        const auto [range, atten] = SorenDSP::autoPadOutput (params.number ("inputGain") + params.number ("inputRange"));
        u["outputRange"] = range;
        u["outputAtten"] = atten;

        if (! params.isOn ("channelLink"))
        {
            const auto [rangeR, attenR] = SorenDSP::autoPadOutput (params.number ("inputGainR") + params.number ("inputRangeR"));
            u["outputRangeR"] = rangeR;
            u["outputAttenR"] = attenR;
        }
        else
        {
            u["outputRangeR"] = range;
            u["outputAttenR"] = atten;
        }
    }
    params.setNumbers (u);
}

void ManiSorenEditor::Page::paint (juce::Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    static std::map<float, juce::Image> cache;
    auto& image = cache[scale];

    if (image.isNull())
    {
        image = juce::Image (juce::Image::ARGB, juce::roundToInt (designWidth * scale), juce::roundToInt (designHeight * scale), true);
        juce::Graphics ig (image);
        ig.addTransform (juce::AffineTransform::scale (scale));
        ig.fillAll (Palette::pageBackground);

        const auto plate = juce::Rectangle<float> (0, (float) faceplateTop, (float) RackFaceplate::width, (float) RackFaceplate::height);
        juce::Path shape;
        shape.addRoundedRectangle (plate, 3);
        CssDraw::boxShadow (ig, shape, juce::Colour ((juce::uint8) 0, 0, 0, 0.95f), 72, { 0, 32 });
        ig.setColour (juce::Colour ((juce::uint8) 255, (juce::uint8) 255, (juce::uint8) 255, 0.08f));
        ig.drawRoundedRectangle (plate.expanded (0.5f), 3.5f, 1);
    }

    g.drawImage (image, getLocalBounds().toFloat());
}
