#include "OddHarmonicsSaturator.h"

void OddHarmonicsSaturator::prepare (const juce::dsp::ProcessSpec& spec)
{
    oversampling.initProcessing (spec.maximumBlockSize);
    oversampling.reset();
    highRate = spec.sampleRate * 4.0;
    for (auto* v : { &amount, &drive, &intensity, &toneCoeff, &mix, &output, &active })
        v->reset (highRate, 0.03);
    output.setCurrentAndTargetValue (1.0f);
    for (int c = 0; c < 2; ++c) envelope[c] = lowpass[c] = 0.0f;
}

void OddHarmonicsSaturator::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    amount.setTargetValue (s.amount);
    drive.setTargetValue (1.0f + 7.0f * s.drive);
    intensity.setTargetValue (s.intensity);
    const float cutoff = 1500.0f * std::pow (12.0f, s.tone); // 1,5 a 18 kHz
    toneCoeff.setTargetValue (1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / (float) highRate));
    mix.setTargetValue (s.on ? s.mix : 0.0f);
    output.setTargetValue (s.on ? juce::Decibels::decibelsToGain (s.outputDb) : 1.0f);
    active.setTargetValue (s.on ? 1.0f : 0.0f);

    const float decay = std::exp (-1.0f / (0.1f * (float) highRate));
    juce::dsp::AudioBlock<float> block (buffer);
    auto up = oversampling.processSamplesUp (block);

    for (size_t n = 0; n < up.getNumSamples(); ++n)
    {
        const float a = amount.getNextValue(), k = drive.getNextValue(), h = intensity.getNextValue();
        const float t = toneCoeff.getNextValue(), m = mix.getNextValue();
        const float g = output.getNextValue(), on = active.getNextValue();
        const float norm = 1.0f / std::tanh (k);

        for (size_t c = 0; c < up.getNumChannels(); ++c)
        {
            float* data = up.getChannelPointer (c);
            const float x = data[n];
            envelope[c] = juce::jmax (std::abs (x), envelope[c] * decay, 1.0e-6f);
            const float u = juce::jlimit (-1.0f, 1.0f, x / envelope[c]);
            const float u2 = u * u;

            // Chebyshev: con una senoide, T3/T5/T7 generan SOLO el armónico 3/5/7
            const float t3 = u * (4.0f * u2 - 3.0f);
            const float t5 = u * (u2 * (16.0f * u2 - 20.0f) + 5.0f);
            const float t7 = u * (u2 * (u2 * (64.0f * u2 - 112.0f) + 56.0f) - 7.0f);
            const float cheb = h * (-0.20f * t3 + 0.08f * t5 - 0.035f * t7);

            // Saturación progresiva (función impar): densidad y orden superior
            const float dense = std::tanh (k * u) * norm - u;

            const float harmonics = envelope[c] * (cheb + a * 0.6f * dense);
            lowpass[c] += t * (harmonics - lowpass[c]);

            float y = (x + m * lowpass[c]) * g;

            // Protección de picos: rodilla desde 0.9, techo 1.0
            const float mag = std::abs (y);
            if (mag > 0.9f)
                y += on * (std::copysign (0.9f + 0.1f * std::tanh ((mag - 0.9f) * 10.0f), y) - y);
            data[n] = y;
        }
    }
    oversampling.processSamplesDown (block);
}
