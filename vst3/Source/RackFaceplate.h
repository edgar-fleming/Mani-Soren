#pragma once

#include "HardwareControls.h"
#include "WebParameters.h"

class RackFaceplate : public juce::Component, public juce::TooltipClient
{
public:
    static constexpr int width = 1320, height = 262;

    explicit RackFaceplate (WebParameters&);

    void refresh();
    void setMeters (int tubeLedL, int tubeLedR, float biasL1, float biasL2, float biasR1, float biasR2);

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

private:
    struct ChannelPatch
    {
        std::optional<double> xOverFreq, xOverMultiplier, filterMode, inputGain, inputRange, outputAtten, outputRange, symmetry;
    };
    void updateChannel (char channel, const ChannelPatch&);
    void togglePower();

    std::unique_ptr<HardwareKnob> makeKnob (HardwareKnob::Config, float x, float y);
    std::unique_ptr<HardwareToggle> makeToggle (std::vector<KnobOption>, HardwareToggle::LabelPlacement, float centreX, float top, bool large = false);

    WebParameters& params;

    std::unique_ptr<HardwareKnob> xOverL, xOverR, modeL, modeR, inputGainL, inputGainR, outputAttL, outputAttR,
                                  symmetryL, symmetryR, xFade;
    std::unique_ptr<HardwareToggle> multL, multR, inRangeL, inRangeR, outRangeL, outRangeR,
                                    feedback, xform, status, mute, solo, msIn, msOut, mains;
    SignalLed signalLedL, signalLedR;
    BiasMatrix biasMatrix;
    JewelLamp jewelLamp;

    juce::String readout;
    juce::Rectangle<float> readoutKnob;
    juce::Point<float> lastMouse;
};
