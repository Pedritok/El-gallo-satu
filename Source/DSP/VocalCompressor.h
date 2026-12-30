#pragma once
#include <juce_dsp/juce_dsp.h>

class VocalCompressor
{
public:
    struct Settings { float thresholdDb, ratio, attackMs, releaseMs, kneeDb, makeupDb, mix; bool on; };
    void prepare (double sampleRate);
    void process (juce::AudioBuffer<float>&, const Settings&);
    float getGainReductionDb() const { return meter.load(); }
private:
    double rate = 44100.0;
    float reduction = 0.0f;
    juce::SmoothedValue<float> threshold, ratio, knee, makeup, mix;
    std::atomic<float> meter { 0.0f };
};
