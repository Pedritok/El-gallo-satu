#pragma once
#include "PluginProcessor.h"

struct GalloLook : juce::LookAndFeel_V4
{
    GalloLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

class GalloEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GalloEditor (GalloProcessor&);
    ~GalloEditor() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
private:
    using APVTS = juce::AudioProcessorValueTreeState;
    void timerCallback() override;
    void knob (const char* id, const char* name, int x, int y);
    void toggle (const char* id, const char* name, int x, int y, int w);
    void applyPreset (int);
    void drawBackground (juce::Graphics&);

    GalloProcessor& gallo;
    GalloLook look;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::ToggleButton> toggles;
    juce::OwnedArray<APVTS::SliderAttachment> sliderLinks;
    juce::OwnedArray<APVTS::ButtonAttachment> buttonLinks;
    juce::ComboBox presets, order;
    std::unique_ptr<APVTS::ComboBoxAttachment> orderLink;
    juce::Image background;
    float in = 0, out = 0, gr = 0;
};
