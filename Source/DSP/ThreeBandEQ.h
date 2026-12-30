#pragma once
#include <juce_dsp/juce_dsp.h>

class ThreeBandEQ
{
public:
    struct Settings { float lowHz, lowDb, midHz, midDb, midQ, highHz, highDb; bool on; };
    void prepare (const juce::dsp::ProcessSpec&);
    void process (juce::AudioBuffer<float>&, const Settings&);
private:
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    void update (int numSamples);
    Filter low, mid, high;
    juce::SmoothedValue<float> value[7];
    double rate = 44100.0;
    bool first = true;
};
