#include "PluginEditor.h"

GalloEditor::GalloEditor (GalloProcessor& p) : AudioProcessorEditor (p), gallo (p), controls (p)
{
    addAndMakeVisible (controls);
    setSize (520, 640);
    startTimerHz (30);
}

void GalloEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff101216));
    auto db = [] (float v) { return juce::String (juce::Decibels::gainToDecibels (v, -100.0f), 1); };
    g.setColour (juce::Colours::white);
    g.drawText ("IN " + db (gallo.inputPeak.load()) + " dB    GR -"
                    + juce::String (gallo.compressor.getGainReductionDb(), 1) + " dB    OUT "
                    + db (gallo.outputPeak.load()) + " dB",
                0, 0, getWidth(), 40, juce::Justification::centred);
}

void GalloEditor::resized() { controls.setBounds (getLocalBounds().withTrimmedTop (40)); }
