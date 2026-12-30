#pragma once
#include <juce_dsp/juce_dsp.h>

class OddHarmonicsSaturator
{
public:
    // amount, drive, intensity, tone, mix: 0..1
    struct Settings { float amount, drive, intensity, tone, mix, outputDb; bool on; };
    void prepare (const juce::dsp::ProcessSpec&);
    void process (juce::AudioBuffer<float>&, const Settings&);
    int getLatency() const { return juce::roundToInt (oversampling.getLatencyInSamples()); }
private:
    juce::dsp::Oversampling<float> oversampling { 2, 2, // 4x
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::SmoothedValue<float> amount, drive, intensity, toneCoeff, mix, output, active;
    float envelope[2] {}, lowpass[2] {};
    double highRate = 176400.0;
};
