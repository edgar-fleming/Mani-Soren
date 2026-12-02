#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class HeaderBar : public juce::Component
{
public:
    static constexpr int width = 1320, height = 48;

    HeaderBar();
    ~HeaderBar() override;

    void setState (int activePresetIndex, bool channelLink, bool autoPad, float uiScale);

    std::function<void (int presetIndex)> onApplyPreset;
    std::function<void()> onReset, onToggleChannelLink, onToggleAutoPad;
    std::function<void (float)> onScaleChange;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class Look;
    class Button;

    void stepPreset (int direction);

    std::unique_ptr<Look> look;
    std::unique_ptr<Button> prev, next, reset, link, autoPad;
    juce::ComboBox presets, size;
    int activePreset = -1;
};
