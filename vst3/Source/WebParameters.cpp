#include "WebParameters.h"

juce::String jsNumber (double v)
{
    v += 0.0;
    if (v == std::floor (v))
        return juce::String ((juce::int64) v);
    return juce::String (v);
}

WebParameters::WebParameters (juce::AudioProcessorValueTreeState& s) : state (s) {}

double WebParameters::number (const juce::String& id) const
{
    auto* p = state.getParameter (id);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p))
        return choice->getCurrentChoiceName().getDoubleValue();
    if (auto* toggle = dynamic_cast<juce::AudioParameterBool*> (p))
        return toggle->get() ? 1.0 : 0.0;
    return (double) dynamic_cast<juce::AudioParameterFloat*> (p)->get();
}

int WebParameters::index (const juce::String& id) const
{
    return dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (id))->getIndex();
}

void WebParameters::setNumber (const juce::String& id, double webValue)
{
    auto* p = state.getParameter (id);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p))
        write (*p, choice->convertTo0to1 ((float) choice->choices.indexOf (jsNumber (webValue))));
    else if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr)
        write (*p, webValue >= 0.5 ? 1.0f : 0.0f);
    else
        write (*p, p->convertTo0to1 ((float) webValue));
}

void WebParameters::setIndex (const juce::String& id, int choiceIndex)
{
    auto* p = state.getParameter (id);
    write (*p, p->convertTo0to1 ((float) choiceIndex));
}

void WebParameters::setNumbers (const std::map<juce::String, double>& values)
{
    for (auto& [id, v] : values)
    {
        if (id.startsWith ("filterMode"))
            setIndex (id, (int) v);
        else
            setNumber (id, v);
    }
}

void WebParameters::beginDrag()
{
    dragging = true;
}

void WebParameters::endDrag()
{
    for (auto* p : dragGestures)
        p->endChangeGesture();
    dragGestures.clear();
    dragging = false;
}

void WebParameters::write (juce::RangedAudioParameter& p, float normalised)
{
    if (p.getValue() == normalised)
        return;

    if (! dragging)
    {
        p.beginChangeGesture();
        p.setValueNotifyingHost (normalised);
        p.endChangeGesture();
        return;
    }

    if (dragGestures.insert (&p).second)
        p.beginChangeGesture();
    p.setValueNotifyingHost (normalised);
}
