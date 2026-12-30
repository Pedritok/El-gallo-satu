// Mide H1..H7 del saturador con una senoide de 1 kHz a -6 dBFS
#include "../Source/DSP/OddHarmonicsSaturator.h"
#include <cstdio>

int main()
{
    const int size = 48000;
    OddHarmonicsSaturator sat;
    sat.prepare ({ 48000.0, (juce::uint32) size, 2 });
    juce::AudioBuffer<float> b (2, size);
    for (int pass = 0; pass < 2; ++pass)
    {
        for (int c = 0; c < 2; ++c)
            for (int n = 0; n < size; ++n)
                b.setSample (c, n, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * n / 48.0));
        sat.process (b, { 0.3f, 0.25f, 0.5f, 1.0f, 1.0f, 0.0f, true });
    }
    double fundamental = 1.0;
    for (int h = 1; h <= 7; ++h)
    {
        double re = 0, im = 0;
        for (int n = 0; n < size; ++n)
        {
            const double w = juce::MathConstants<double>::twoPi * h * n / 48.0;
            re += b.getSample (0, n) * std::cos (w);
            im += b.getSample (0, n) * std::sin (w);
        }
        const double a = 2.0 * std::sqrt (re * re + im * im) / size;
        if (h == 1) fundamental = a;
        std::printf ("H%d: %7.1f dB\n", h, 20.0 * std::log10 (a / fundamental + 1.0e-12));
    }
}
