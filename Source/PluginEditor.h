#pragma once
#include "PluginProcessor.h"

// Editor provisional: todos los parámetros + medidores reales
class GalloEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GalloEditor (GalloProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint (0, 0, getWidth(), 40); }
    GalloProcessor& gallo;
    juce::GenericAudioProcessorEditor controls;
};
