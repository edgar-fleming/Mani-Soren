#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

    const juce::StringArray xOverFreqChoices    { "70", "100", "150", "220", "330", "470" };
    const juce::StringArray xOverMultChoices    { "1", "10" };
    const juce::StringArray filterModeChoices   { "FLAT", "HP", "LP", "BAND_PASS", "BAND_REJECT", "WIDE_MID" };
    const juce::StringArray inputRangeChoices   { "0", "10", "20" };
    const juce::StringArray outputRangeChoices  { "0", "-10", "-20" };
    const juce::StringArray feedbackChoices     { "0", "5", "10" };
    const juce::StringArray transformerChoices  { "NANO", "SIFE" };
    const juce::StringArray oversamplingChoices { "OFF", "2X" };

    void addChoice (Layout& layout, const juce::String& id, const juce::String& name,
                    const juce::StringArray& choices, const juce::String& defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { id, 1 }, name, choices, choices.indexOf (defaultValue)));
    }

    void addFloat (Layout& layout, const juce::String& id, const juce::String& name,
                   float min, float max, float step, float defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (min, max, step), defaultValue));
    }

    void addBool (Layout& layout, const juce::String& id, const juce::String& name, bool defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, defaultValue));
    }

    void addChannel (Layout& layout, const juce::String& suffix, const juce::String& channelName)
    {
        addChoice (layout, "xOverFreq" + suffix,       "X-Over " + channelName,       xOverFreqChoices,   "150");
        addChoice (layout, "xOverMultiplier" + suffix, "X-Over x10 " + channelName,   xOverMultChoices,   "1");
        addChoice (layout, "filterMode" + suffix,      "Mode " + channelName,         filterModeChoices,  "FLAT");
        addFloat  (layout, "inputGain" + suffix,       "Input Gain " + channelName,   -0.5f, 10.5f, 0.5f, 0.0f);
        addChoice (layout, "inputRange" + suffix,      "Input Range " + channelName,  inputRangeChoices,  "0");
        addFloat  (layout, "outputAtten" + suffix,     "Output Att " + channelName,   -10.5f, 0.5f, 0.5f, 0.0f);
        addChoice (layout, "outputRange" + suffix,     "Output Range " + channelName, outputRangeChoices, "0");
        addFloat  (layout, "symmetry" + suffix,        "Symmetry " + channelName,     0.0f, 100.0f, 1.0f, 50.0f);
    }

    Layout createParameterLayout()
    {
        Layout layout;

        addBool (layout, "channelLink", "L/R Linked", true);
        addChannel (layout, "", "L/M");
        addChannel (layout, "R", "R/S");

        addChoice (layout, "feedback",     "Feedback",       feedbackChoices,     "0");
        addChoice (layout, "transformer",  "X-form",         transformerChoices,  "SIFE");
        addBool   (layout, "autoPad",      "Level Match",    true);
        addFloat  (layout, "xFade",        "X-Fade",         0.0f, 100.0f, 1.0f, 100.0f);
        addBool   (layout, "dacProtection", "DAC Protection", false);
        addChoice (layout, "oversampling", "Oversampling",   oversamplingChoices, "2X");

        addBool (layout, "msIn",       "MS On Input",  false);
        addBool (layout, "msOut",      "MS On Output", false);
        addBool (layout, "solo",       "Solo",         false);
        addBool (layout, "muteL",      "Mute L/M",     false);
        addBool (layout, "muteR",      "Mute R/S",     false);
        addBool (layout, "hardBypass", "Hard BP",      false);
        addBool (layout, "power",      "Power",        true);

        return layout;
    }
}

ManiSorenProcessor::ManiSorenProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "ManiSoren", createParameterLayout()),
      channelLink      (parameters.getRawParameterValue ("channelLink")),
      xOverFreq        (parameters.getRawParameterValue ("xOverFreq")),
      xOverMultiplier  (parameters.getRawParameterValue ("xOverMultiplier")),
      filterMode       (parameters.getRawParameterValue ("filterMode")),
      inputGain        (parameters.getRawParameterValue ("inputGain")),
      inputRange       (parameters.getRawParameterValue ("inputRange")),
      symmetry         (parameters.getRawParameterValue ("symmetry")),
      feedback         (parameters.getRawParameterValue ("feedback")),
      transformer      (parameters.getRawParameterValue ("transformer")),
      outputAtten      (parameters.getRawParameterValue ("outputAtten")),
      outputRange      (parameters.getRawParameterValue ("outputRange")),
      autoPad          (parameters.getRawParameterValue ("autoPad")),
      xFade            (parameters.getRawParameterValue ("xFade")),
      dacProtection    (parameters.getRawParameterValue ("dacProtection")),
      oversampling     (parameters.getRawParameterValue ("oversampling")),
      xOverFreqR       (parameters.getRawParameterValue ("xOverFreqR")),
      xOverMultiplierR (parameters.getRawParameterValue ("xOverMultiplierR")),
      filterModeR      (parameters.getRawParameterValue ("filterModeR")),
      inputGainR       (parameters.getRawParameterValue ("inputGainR")),
      inputRangeR      (parameters.getRawParameterValue ("inputRangeR")),
      outputAttenR     (parameters.getRawParameterValue ("outputAttenR")),
      outputRangeR     (parameters.getRawParameterValue ("outputRangeR")),
      symmetryR        (parameters.getRawParameterValue ("symmetryR")),
      msIn             (parameters.getRawParameterValue ("msIn")),
      msOut            (parameters.getRawParameterValue ("msOut")),
      solo             (parameters.getRawParameterValue ("solo")),
      muteL            (parameters.getRawParameterValue ("muteL")),
      muteR            (parameters.getRawParameterValue ("muteR")),
      hardBypass       (parameters.getRawParameterValue ("hardBypass")),
      power            (parameters.getRawParameterValue ("power"))
{
}

void ManiSorenProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    dsp.setSampleRate (sampleRate);
    dsp.resetStates();
    setLatencySamples (dsp.getLatencySamples());
}

SorenParameters ManiSorenProcessor::readParameters() const
{
    static constexpr double xOverFreqValues[]   { 70, 100, 150, 220, 330, 470 };
    static constexpr double xOverMultValues[]   { 1, 10 };
    static constexpr FilterMode filterModes[]   { FilterMode::FLAT, FilterMode::HP, FilterMode::LP,
                                                  FilterMode::BAND_PASS, FilterMode::BAND_REJECT, FilterMode::WIDE_MID };
    static constexpr double inputRangeValues[]  { 0, 10, 20 };
    static constexpr double outputRangeValues[] { 0, -10, -20 };
    static constexpr double feedbackValues[]    { 0, 5, 10 };

    auto index = [] (const std::atomic<float>* p) { return (int) p->load(); };
    auto isOn  = [] (const std::atomic<float>* p) { return p->load() >= 0.5f; };
    auto value = [] (const std::atomic<float>* p) { return (double) p->load(); };

    SorenParameters s;
    s.channelLink = isOn (channelLink);
    s.xOverFreq = xOverFreqValues[index (xOverFreq)];
    s.xOverMultiplier = xOverMultValues[index (xOverMultiplier)];
    s.filterMode = filterModes[index (filterMode)];
    s.inputGain = value (inputGain);
    s.inputRange = inputRangeValues[index (inputRange)];
    s.symmetry = value (symmetry);
    s.feedback = feedbackValues[index (feedback)];
    s.transformer = index (transformer) == 0 ? TransformerType::NANO : TransformerType::SIFE;
    s.outputAtten = value (outputAtten);
    s.outputRange = outputRangeValues[index (outputRange)];
    s.autoPad = isOn (autoPad);
    s.xFade = value (xFade);
    s.dacProtection = isOn (dacProtection);
    s.oversampling = index (oversampling) == 0 ? OversamplingMode::OFF : OversamplingMode::X2;
    s.xOverFreqR = xOverFreqValues[index (xOverFreqR)];
    s.xOverMultiplierR = xOverMultValues[index (xOverMultiplierR)];
    s.filterModeR = filterModes[index (filterModeR)];
    s.inputGainR = value (inputGainR);
    s.inputRangeR = inputRangeValues[index (inputRangeR)];
    s.outputAttenR = value (outputAttenR);
    s.outputRangeR = outputRangeValues[index (outputRangeR)];
    s.symmetryR = value (symmetryR);
    s.msIn = isOn (msIn);
    s.msOut = isOn (msOut);
    s.solo = isOn (solo);
    s.muteL = isOn (muteL);
    s.muteR = isOn (muteR);
    s.hardBypass = isOn (hardBypass);
    s.power = isOn (power);
    return s;
}

bool ManiSorenProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ManiSorenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (resetDspRequested.exchange (false))
        dsp.resetStates();

    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);
    dsp.process (left, right, left, right, buffer.getNumSamples(), readParameters());

    const auto& m = dsp.getLatestMetrics();
    tubeLedL = (int) m.tubeLedL;
    tubeLedR = (int) m.tubeLedR;
    biasL1 = (float) m.biasL1;
    biasL2 = (float) m.biasL2;
    biasR1 = (float) m.biasR1;
    biasR2 = (float) m.biasR2;
}

float ManiSorenProcessor::getUiScale() const
{
    return (float) parameters.state.getProperty ("uiScale", 1.0);
}

void ManiSorenProcessor::setUiScale (float scale)
{
    parameters.state.setProperty ("uiScale", scale, nullptr);
}

void ManiSorenProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ManiSorenProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* ManiSorenProcessor::createEditor()
{
    return new ManiSorenEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ManiSorenProcessor();
}
