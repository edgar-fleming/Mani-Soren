#pragma once

#include "PluginProcessor.h"
#include "HeaderBar.h"
#include "RackFaceplate.h"
#include "WebParameters.h"

class ManiSorenEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ManiSorenEditor (ManiSorenProcessor&);
    ~ManiSorenEditor() override;

private:
    static constexpr int designWidth = 1320, designHeight = 320, faceplateTop = 58;

    class Page : public juce::Component
    {
    public:
        void paint (juce::Graphics&) override;
    };

    void timerCallback() override;
    void refresh();
    void setScale (float);

    void applyPreset (int index);
    void resetDefaults();
    void toggleChannelLink();
    void toggleAutoPad();

    ManiSorenProcessor& maniProcessor;
    WebParameters params;
    Page page;
    HeaderBar header;
    RackFaceplate faceplate;
    juce::TooltipWindow tooltips { this, 700 };
    std::vector<std::unique_ptr<juce::ParameterAttachment>> attachments;
};
