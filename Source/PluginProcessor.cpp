#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto knob = [&] (const char* id, const char* name, float lo, float hi, float def, float centre = 0.0f)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > 0.0f) range.setSkewForCentre (centre);
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def));
    };
    auto toggle = [&] (const char* id, const char* name, bool def)
    { layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };

    toggle ("eqOn", "EQ On", true);
    knob ("lowHz", "Low Freq (Hz)", 40, 500, 120, 140);
    knob ("lowDb", "Low Gain (dB)", -15, 15, 0);
    knob ("midHz", "Mid Freq (Hz)", 200, 6000, 1500, 1200);
    knob ("midDb", "Mid Gain (dB)", -15, 15, 0);
    knob ("midQ", "Mid Q", 0.3f, 8, 1, 1.5f);
    knob ("highHz", "High Freq (Hz)", 2000, 18000, 8000, 7000);
    knob ("highDb", "High Gain (dB)", -15, 15, 0);
    toggle ("compOn", "Comp On", true);
    knob ("threshold", "Threshold (dB)", -48, 0, -18);
    knob ("ratio", "Ratio", 1, 20, 3, 4);
    knob ("attack", "Attack (ms)", 0.1f, 100, 10, 10);
    knob ("release", "Release (ms)", 20, 1000, 120, 150);
    knob ("knee", "Knee (dB)", 0, 18, 6);
    knob ("makeup", "Makeup (dB)", 0, 24, 3);
    knob ("compMix", "Comp Mix", 0, 1, 1);
    toggle ("satOn", "Saturator On", true);
    knob ("saturation", "Saturation", 0, 1, 0.3f);
    knob ("drive", "Drive", 0, 1, 0.25f);
    knob ("intensity", "Harmonic Intensity", 0, 1, 0.35f);
    knob ("tone", "Tone", 0, 1, 0.7f);
    knob ("satMix", "Sat Mix", 0, 1, 1);
    knob ("output", "Output (dB)", -18, 12, 0);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "order", 1 }, "Order",
        juce::StringArray { "EQ > Comp > Sat", "Comp > EQ > Sat", "EQ > Sat > Comp" }, 0));
    toggle ("bypass", "Bypass", false);
    return layout;
}

GalloProcessor::GalloProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "GALLO", createLayout()) {}

bool GalloProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void GalloProcessor::prepareToPlay (double sampleRate, int blockSize)
{
    maxBlock = juce::jmax (1, blockSize);
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };
    eq.prepare (spec);
    compressor.prepare (sampleRate);
    saturator.prepare (spec);
    setLatencySamples (saturator.getLatency());
    dryDelay.prepare (spec);
    dryDelay.setDelay ((float) saturator.getLatency());
    dry.setSize (2, maxBlock);
    bypassMix.reset (sampleRate, 0.02);
    bypassMix.setCurrentAndTargetValue (get ("bypass"));
}

void GalloProcessor::processBlock (juce::AudioBuffer<float>& full, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    float inPeak = 0.0f, outPeak = 0.0f;

    // El host puede mandar bloques mayores que los anunciados: se trocean
    for (int start = 0; start < full.getNumSamples(); start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, full.getNumSamples() - start);
        juce::AudioBuffer<float> buffer (full.getArrayOfWritePointers(), 2, start, n);
        inPeak = juce::jmax (inPeak, buffer.getMagnitude (0, n));

        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                dryDelay.pushSample (c, buffer.getSample (c, i));
                dry.setSample (c, i, dryDelay.popSample (c));
            }

        const ThreeBandEQ::Settings e { get ("lowHz"), get ("lowDb"), get ("midHz"), get ("midDb"),
                                        get ("midQ"), get ("highHz"), get ("highDb"), get ("eqOn") > 0.5f };
        const VocalCompressor::Settings k { get ("threshold"), get ("ratio"), get ("attack"), get ("release"),
                                            get ("knee"), get ("makeup"), get ("compMix"), get ("compOn") > 0.5f };
        const OddHarmonicsSaturator::Settings s { get ("saturation"), get ("drive"), get ("intensity"),
                                                  get ("tone"), get ("satMix"), get ("output"), get ("satOn") > 0.5f };
        const int order = juce::roundToInt (get ("order"));

        if (order == 1) { compressor.process (buffer, k); eq.process (buffer, e); saturator.process (buffer, s); }
        else
        {
            eq.process (buffer, e);
            if (order == 2) { saturator.process (buffer, s); compressor.process (buffer, k); }
            else            { compressor.process (buffer, k); saturator.process (buffer, s); }
        }

        bypassMix.setTargetValue (get ("bypass"));
        for (int i = 0; i < n; ++i)
        {
            const float b = bypassMix.getNextValue();
            for (int c = 0; c < 2; ++c)
                buffer.setSample (c, i, buffer.getSample (c, i) * (1.0f - b) + dry.getSample (c, i) * b);
        }
        outPeak = juce::jmax (outPeak, buffer.getMagnitude (0, n));
    }
    inputPeak.store (inPeak);
    outputPeak.store (outPeak);
}

void GalloProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, data);
}

void GalloProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* GalloProcessor::createEditor() { return new GalloEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GalloProcessor(); }
