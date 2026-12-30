#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/ThreeBandEQ.h"
#include "DSP/VocalCompressor.h"
#include "DSP/OddHarmonicsSaturator.h"

class GalloProcessor : public juce::AudioProcessor
{
public:
    GalloProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "El Gallo Sat"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter ("bypass"); }

    juce::AudioProcessorValueTreeState state;
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f };
    VocalCompressor compressor;
private:
    float get (const char* id) const { return state.getRawParameterValue (id)->load(); }
    ThreeBandEQ eq;
    OddHarmonicsSaturator saturator;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 1024 };
    juce::AudioBuffer<float> dry;
    juce::SmoothedValue<float> bypassMix;
    int maxBlock = 512;
};
