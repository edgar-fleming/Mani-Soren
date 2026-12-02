#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include <set>

class WebParameters
{
public:
    explicit WebParameters (juce::AudioProcessorValueTreeState&);

    double number (const juce::String& id) const;
    int index (const juce::String& id) const;
    bool isOn (const juce::String& id) const { return number (id) >= 0.5; }

    void setNumber (const juce::String& id, double webValue);
    void setIndex (const juce::String& id, int choiceIndex);
    void setNumbers (const std::map<juce::String, double>&);

    void beginDrag();
    void endDrag();

private:
    void write (juce::RangedAudioParameter&, float normalised);

    juce::AudioProcessorValueTreeState& state;
    bool dragging = false;
    std::set<juce::RangedAudioParameter*> dragGestures;
};

juce::String jsNumber (double);
