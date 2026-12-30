#include "ThreeBandEQ.h"

void ThreeBandEQ::prepare (const juce::dsp::ProcessSpec& spec)
{
    rate = spec.sampleRate;
    for (auto& v : value) v.reset (rate, 0.05);
    first = true;
    for (auto& v : value) v.setCurrentAndTargetValue (0.0f);
    value[0].setCurrentAndTargetValue (120.0f); value[2].setCurrentAndTargetValue (1500.0f);
    value[4].setCurrentAndTargetValue (1.0f);   value[5].setCurrentAndTargetValue (8000.0f);
    update (0);
    low.prepare (spec); mid.prepare (spec); high.prepare (spec);
}

void ThreeBandEQ::update (int n)
{
    float v[7];
    for (int i = 0; i < 7; ++i) v[i] = value[i].skip (n);
    using C = juce::dsp::IIR::ArrayCoefficients<float>;
    const float maxHz = (float) rate * 0.45f;
    auto gain = [] (float db) { return juce::Decibels::decibelsToGain (db); };
    *low.state  = C::makeLowShelf   (rate, juce::jmin (v[0], maxHz), 0.707f, gain (v[1]));
    *mid.state  = C::makePeakFilter (rate, juce::jmin (v[2], maxHz), v[4], gain (v[3]));
    *high.state = C::makeHighShelf  (rate, juce::jmin (v[5], maxHz), 0.707f, gain (v[6]));
}

void ThreeBandEQ::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    const float target[7] { s.lowHz, s.on ? s.lowDb : 0.0f, s.midHz, s.on ? s.midDb : 0.0f,
                            s.midQ, s.highHz, s.on ? s.highDb : 0.0f };
    for (int i = 0; i < 7; ++i)
    {
        if (first) value[i].setCurrentAndTargetValue (target[i]);
        else       value[i].setTargetValue (target[i]);
    }
    first = false;

    juce::dsp::AudioBlock<float> block (buffer);
    for (size_t pos = 0; pos < block.getNumSamples(); pos += 32)
    {
        auto part = block.getSubBlock (pos, juce::jmin ((size_t) 32, block.getNumSamples() - pos));
        update ((int) part.getNumSamples());
        juce::dsp::ProcessContextReplacing<float> context (part);
        low.process (context); mid.process (context); high.process (context);
    }
}
