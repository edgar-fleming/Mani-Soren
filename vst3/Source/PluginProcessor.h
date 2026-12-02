#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "SorenDSP.h"

class ManiSorenProcessor : public juce::AudioProcessor
{
public:
    ManiSorenProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    SorenParameters readParameters() const;

    std::atomic<int> tubeLedL { 0 }, tubeLedR { 0 };
    std::atomic<float> biasL1 { 0 }, biasL2 { 0 }, biasR1 { 0 }, biasR2 { 0 };

    std::atomic<bool> resetDspRequested { false };

    int activePresetIndex = -1;

    float getUiScale() const;
    void setUiScale (float scale);

private:
    SorenDSP dsp;

    std::atomic<float>* channelLink;
    std::atomic<float>* xOverFreq;
    std::atomic<float>* xOverMultiplier;
    std::atomic<float>* filterMode;
    std::atomic<float>* inputGain;
    std::atomic<float>* inputRange;
    std::atomic<float>* symmetry;
    std::atomic<float>* feedback;
    std::atomic<float>* transformer;
    std::atomic<float>* outputAtten;
    std::atomic<float>* outputRange;
    std::atomic<float>* autoPad;
    std::atomic<float>* xFade;
    std::atomic<float>* dacProtection;
    std::atomic<float>* oversampling;
    std::atomic<float>* xOverFreqR;
    std::atomic<float>* xOverMultiplierR;
    std::atomic<float>* filterModeR;
    std::atomic<float>* inputGainR;
    std::atomic<float>* inputRangeR;
    std::atomic<float>* outputAttenR;
    std::atomic<float>* outputRangeR;
    std::atomic<float>* symmetryR;
    std::atomic<float>* msIn;
    std::atomic<float>* msOut;
    std::atomic<float>* solo;
    std::atomic<float>* muteL;
    std::atomic<float>* muteR;
    std::atomic<float>* hardBypass;
    std::atomic<float>* power;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ManiSorenProcessor)
};
