#include "VocalCompressor.h"

void VocalCompressor::prepare (double sampleRate)
{
    rate = sampleRate;
    reduction = 0.0f;
    for (auto* v : { &threshold, &ratio, &knee, &makeup, &mix }) v->reset (rate, 0.03);
    ratio.setCurrentAndTargetValue (1.0f);
}

// Detector de pico enlazado en estéreo, rodilla suave, ataque/release en dB
void VocalCompressor::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    threshold.setTargetValue (s.thresholdDb);
    ratio.setTargetValue (s.ratio);
    knee.setTargetValue (s.kneeDb);
    makeup.setTargetValue (s.makeupDb);
    mix.setTargetValue (s.on ? s.mix : 0.0f);

    const float attack  = std::exp (-1.0f / (0.001f * s.attackMs  * (float) rate));
    const float release = std::exp (-1.0f / (0.001f * s.releaseMs * (float) rate));
    float maxReduction = 0.0f;

    for (int n = 0; n < buffer.getNumSamples(); ++n)
    {
        float peak = 0.0f;
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            peak = juce::jmax (peak, std::abs (buffer.getSample (c, n)));

        const float over = juce::Decibels::gainToDecibels (peak, -100.0f) - threshold.getNextValue();
        const float w = juce::jmax (0.01f, knee.getNextValue());
        const float slope = 1.0f - 1.0f / ratio.getNextValue();
        float wanted = 0.0f;
        if (over >= w * 0.5f)       wanted = slope * over;
        else if (over > -w * 0.5f)  wanted = slope * juce::square (over + w * 0.5f) / (2.0f * w);

        const float coeff = wanted > reduction ? attack : release;
        reduction = wanted + coeff * (reduction - wanted);

        const float m = mix.getNextValue();
        const float gain = 1.0f - m + m * juce::Decibels::decibelsToGain (makeup.getNextValue() - reduction);
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            buffer.getWritePointer (c)[n] *= gain;

        maxReduction = juce::jmax (maxReduction, reduction * m);
    }
    meter.store (maxReduction);
}
