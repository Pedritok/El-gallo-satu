#include "PluginEditor.h"
using juce::Colour; using juce::Path;
namespace Colours = juce::Colours;

static const Colour red (0xffe0242f), blue (0xff1e90ff), silver (0xffc9ced6);
static const float pi = juce::MathConstants<float>::pi;

GalloLook::GalloLook()
{
    setColour (juce::Slider::textBoxTextColourId, silver);
    setColour (juce::Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, Colour (0xff15171b));
    setColour (juce::ComboBox::outlineColourId, Colour (0xff434852));
}

void GalloLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                  float start, float end, juce::Slider& s)
{
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.0f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);
    Path track, value;
    track.addCentredArc (c.x, c.y, r, r, 0, start, end, true);
    value.addCentredArc (c.x, c.y, r, r, 0, start, angle, true);
    g.setColour (Colour (0xff30343c)); g.strokePath (track, juce::PathStrokeType (3.0f));
    g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (value, juce::PathStrokeType (3.0f));

    const float k = r - 5.0f;
    g.setColour (Colours::black.withAlpha (0.6f)); g.fillEllipse (c.x - k, c.y - k + 3, k * 2, k * 2);
    g.setGradientFill ({ Colour (0xff6d737d), c.x - k, c.y - k, Colour (0xff101114), c.x + k, c.y + k, false });
    g.fillEllipse (c.x - k, c.y - k, k * 2, k * 2);
    g.setGradientFill ({ Colour (0xff202228), c.x, c.y - k, Colour (0xff3a3e46), c.x, c.y + k, false });
    g.fillEllipse (juce::Rectangle<float> (k * 1.5f, k * 1.5f).withCentre (c));
    g.setColour (Colours::white);
    g.drawLine ({ c.getPointOnCircumference (k * 0.3f, angle), c.getPointOnCircumference (k * 0.85f, angle) }, 2.5f);
}

void GalloLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const float y = (float) b.getHeight() * 0.5f - 6.0f;
    const bool on = b.getToggleState();
    if (on) { g.setColour (red.withAlpha (0.35f)); g.fillEllipse (0, y - 3, 18, 18); }
    g.setColour (on ? red : Colour (0xff3a3e46)); g.fillEllipse (3, y, 12, 12);
    g.setColour (silver);
    g.drawText (b.getButtonText(), 24, 0, b.getWidth() - 24, b.getHeight(), juce::Justification::centredLeft);
}

GalloEditor::GalloEditor (GalloProcessor& p) : AudioProcessorEditor (p), gallo (p)
{
    setLookAndFeel (&look);

    // EQ (izquierda)
    knob ("lowHz", "Low Hz", 22, 100);  knob ("lowDb", "Low dB", 106, 100);
    knob ("midHz", "Mid Hz", 22, 220);  knob ("midDb", "Mid dB", 106, 220); knob ("midQ", "Q", 190, 220);
    knob ("highHz", "High Hz", 22, 340); knob ("highDb", "High dB", 106, 340);
    // Compresor (derecha)
    const char* comp[][2] { { "threshold", "Threshold" }, { "ratio", "Ratio" }, { "attack", "Attack" },
        { "release", "Release" }, { "knee", "Knee" }, { "makeup", "Makeup" }, { "compMix", "Mix" } };
    for (int i = 0; i < 7; ++i) knob (comp[i][0], comp[i][1], 758 + (i % 2) * 120, 100 + (i / 2) * 100);
    // Saturador (abajo)
    const char* sat[][2] { { "drive", "Drive" }, { "saturation", "Saturation" }, { "intensity", "Harmonics" },
        { "tone", "Tone" }, { "satMix", "Mix" }, { "output", "Output" } };
    for (int i = 0; i < 6; ++i) knob (sat[i][0], sat[i][1], 205 + i * 100, 525);

    toggle ("eqOn", "EQ", 200, 62, 62);
    toggle ("compOn", "COMP", 910, 62, 78);
    toggle ("satOn", "ODD HARMONICS", 40, 555, 150);
    toggle ("bypass", "BYPASS", 900, 14, 90);

    presets.setTextWhenNothingSelected ("Elegir preset");
    presets.addItemList ({ "Inicio", "Voz masculina", "Voz femenina", "Regueton", "Reparto cubano",
                           "Trap / Rap", "Suave y calida" }, 1);
    // Los literales con tildes deben leerse como UTF-8
    presets.changeItemText (4, juce::String::fromUTF8 ("Reguet\xc3\xb3n"));
    presets.changeItemText (7, juce::String::fromUTF8 ("Suave y c\xc3\xa1lida"));
    presets.onChange = [this] { applyPreset (presets.getSelectedId() - 1); };
    presets.setBounds (390, 12, 220, 28);
    addAndMakeVisible (presets);

    order.addItemList ({ "EQ > Comp > Sat", "Comp > EQ > Sat", "EQ > Sat > Comp" }, 1);
    order.setBounds (720, 12, 160, 28);
    addAndMakeVisible (order);
    orderLink = std::make_unique<APVTS::ComboBoxAttachment> (p.state, "order", order);

    setSize (1000, 640);
    startTimerHz (30);
}

void GalloEditor::knob (const char* id, const char* name, int x, int y)
{
    auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
    s->setColour (juce::Slider::rotarySliderFillColourId, x > 700 && y < 500 ? blue : red);
    s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    s->setBounds (x, y + 14, 74, 80);
    addAndMakeVisible (s);
    sliderLinks.add (new APVTS::SliderAttachment (gallo.state, id, *s));
    s->textFromValueFunction = [] (double v) { return std::abs (v) >= 100 ? juce::String (juce::roundToInt (v))
                                                                          : juce::String (v, 2); };
    s->updateText();
    auto* l = labels.add (new juce::Label ({}, name));
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::textColourId, Colours::white);
    l->setBounds (x - 4, y, 82, 16);
    addAndMakeVisible (l);
}

void GalloEditor::toggle (const char* id, const char* name, int x, int y, int w)
{
    auto* b = toggles.add (new juce::ToggleButton (name));
    b->setBounds (x, y, w, 24);
    addAndMakeVisible (b);
    buttonLinks.add (new APVTS::ButtonAttachment (gallo.state, id, *b));
}

void GalloEditor::applyPreset (int index)
{
    if (index < 0) return;
    static const char* ids[] { "lowHz", "lowDb", "midDb", "highDb", "threshold", "ratio", "attack",
                               "release", "saturation", "drive", "intensity" };
    static const float values[][11] {
        { 120,  0,    0,    0, -18, 3,  10, 120, 0.3f,  0.25f, 0.35f },
        { 110, -1.5f, 1.5f, 2, -20, 3,  12, 120, 0.3f,  0.25f, 0.35f },
        { 180, -2,    1,    2, -20, 2.5f, 8, 100, 0.2f, 0.2f,  0.3f },
        { 130, -1,    2,    4, -23, 4,   6,  90, 0.4f,  0.35f, 0.45f },
        { 140,  1,    3,    3, -24, 4.5f, 8, 80, 0.5f,  0.45f, 0.55f },
        { 100,  2,    2,    3, -25, 5,   4,  70, 0.55f, 0.55f, 0.6f },
        { 160,  2,   -1,    1, -18, 2,  20, 180, 0.15f, 0.15f, 0.25f } };

    for (auto* param : gallo.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (r->paramID != "bypass" && r->paramID != "order")
                r->setValueNotifyingHost (r->getDefaultValue());

    for (int i = 0; i < 11; ++i)
        if (auto* r = gallo.state.getParameter (ids[i]))
            r->setValueNotifyingHost (r->convertTo0to1 (values[index][i]));
}

// Fondo, bandera y gallo: se dibujan una sola vez para ahorrar CPU
void GalloEditor::drawBackground (juce::Graphics& g)
{
    g.fillAll (Colour (0xff17191e));
    juce::Random random (7);
    for (int y = 0; y < 640; ++y)
    {
        g.setColour (Colours::white.withAlpha (random.nextFloat() * 0.05f));
        g.fillRect (0, y, 1000, 1);
    }
    g.setColour (Colour (0xff0b0c0f)); g.fillRect (0, 0, 1000, 52);
    for (auto r : { juce::Rectangle<float> (10, 58, 270, 440), { 744, 58, 246, 440 }, { 10, 508, 980, 124 } })
    {
        g.setColour (Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, 14);
        g.setColour (silver.withAlpha (0.3f)); g.drawRoundedRectangle (r, 14, 1.5f);
    }
    g.setColour (Colours::white);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("EL GALLO SAT", 150, 0, 220, 52, juce::Justification::centredLeft);
    g.setColour (blue); g.drawText ("KAIBEATS", 16, 0, 130, 52, juce::Justification::centredLeft);
    g.setColour (silver); g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("EQUALIZER", 24, 62, 150, 24, juce::Justification::centredLeft);
    g.drawText ("COMPRESSOR", 758, 62, 150, 24, juce::Justification::centredLeft);

    // Bandera cubana dentro del círculo central
    const float cx = 512, cy = 320, R = 172;
    {
        juce::Graphics::ScopedSaveState save (g);
        Path circle; circle.addEllipse (cx - R, cy - R, R * 2, R * 2);
        g.reduceClipRegion (circle);
        for (int i = 0; i < 5; ++i)
        {
            g.setColour (i % 2 == 0 ? Colour (0xff002a8f) : Colour (0xffdfe3ea));
            g.fillRect (cx - R, cy - R + i * R * 0.4f, R * 2, R * 0.4f + 1);
        }
        Path tri; tri.addTriangle (cx - R, cy - R, cx - R, cy + R, cx + 20, cy);
        g.setColour (Colour (0xffcf142b)); g.fillPath (tri);
        Path star; star.addStar ({ cx - 115, cy }, 5, 11, 29);
        g.setColour (Colours::white); g.fillPath (star);
        g.setColour (Colours::black.withAlpha (0.45f)); g.fillPath (circle);
    }
    g.setColour (silver); g.drawEllipse (cx - R, cy - R, R * 2, R * 2, 4);

    // Gallo (coordenadas relativas al centro del círculo)
    auto shape = [&] (const char* svg, Colour fill)
    {
        auto path = juce::Drawable::parseSVGPath (svg);
        path.applyTransform (juce::AffineTransform::translation (cx, cy));
        g.setColour (Colours::black); g.strokePath (path, juce::PathStrokeType (3.0f));
        g.setGradientFill ({ fill.brighter (0.5f), cx, cy - 120, fill.darker (0.5f), cx, cy + 120, false });
        g.fillPath (path);
    };
    // cola
    shape ("M20 30 C40 -90 120 -120 150 -40 C110 -80 75 -40 60 45 Z", Colour (0xff1456c8));
    shape ("M30 40 C75 -60 145 -55 145 45 C115 -15 85 5 62 60 Z", Colour (0xff10233f));
    shape ("M35 55 C90 -5 140 30 120 100 C105 50 80 55 55 75 Z", Colour (0xff1e90ff));
    // patas
    shape ("M-20 85 L-8 85 L-12 135 L8 148 L-14 143 L-30 152 L-24 136 Z", Colour (0xffe8a317));
    shape ("M20 85 L32 85 L32 133 L54 146 L30 142 L16 152 L20 133 Z", Colour (0xffe8a317));
    // cuerpo, ala, cuello
    shape ("M-65 0 C-30 -5 10 10 62 35 C75 75 30 105 -10 100 C-55 90 -80 45 -65 0 Z", Colour (0xff8f1620));
    shape ("M-30 25 C10 15 50 35 75 75 C45 68 40 85 20 72 C15 88 -5 78 -12 68 C-25 60 -35 45 -30 25 Z", Colour (0xff2b303a));
    shape ("M-50 -85 C-15 -80 -12 -35 15 15 L-8 8 L-10 38 L-28 14 L-42 42 L-52 14 L-72 32 C-70 -10 -80 -60 -50 -85 Z", Colour (0xffe8641c));
    // cresta, cabeza, barbilla, pico, ojo
    shape ("M-72 -80 C-92 -112 -70 -118 -62 -102 C-66 -135 -42 -132 -42 -108 C-32 -132 -12 -115 -24 -100 C-6 -105 -10 -82 -30 -74 Z", red);
    shape ("M-78 -72 C-76 -102 -36 -102 -30 -74 C-30 -55 -50 -48 -68 -56 Z", Colour (0xffc43a1c));
    shape ("M-70 -58 C-84 -38 -80 -18 -66 -22 C-54 -28 -56 -48 -60 -58 Z", red);
    shape ("M-76 -78 L-112 -62 L-90 -60 L-104 -46 L-72 -58 Z", Colour (0xfff2b632));
    g.setColour (Colour (0xffffd54a)); g.fillEllipse (cx - 64, cy - 80, 13, 13);
    g.setColour (Colours::black);      g.fillEllipse (cx - 61, cy - 77, 6, 6);
}

void GalloEditor::timerCallback()
{
    auto db = [] (float v) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -60.0f) + 60) / 60); };
    in  = juce::jmax (db (gallo.inputPeak.load()),  in - 0.03f);
    out = juce::jmax (db (gallo.outputPeak.load()), out - 0.03f);
    gr += 0.4f * (gallo.compressor.getGainReductionDb() - gr);
    repaint (282, 52, 460, 454);
}

void GalloEditor::paint (juce::Graphics& g)
{
    if (background.isNull())
    {
        background = juce::Image (juce::Image::ARGB, 2000, 1280, true);
        juce::Graphics bg (background);
        bg.addTransform (juce::AffineTransform::scale (2.0f));
        drawBackground (bg);
    }
    g.drawImage (background, getLocalBounds().toFloat());

    // Anillo LED reactivo a la salida
    for (int i = 0; i < 60; ++i)
    {
        const float a = (i - 29.5f) / 60.0f * 1.7f * pi;
        const bool lit = i < out * 60;
        const juce::Point<float> c (512, 320);
        g.setColour (lit ? (i > 52 ? red : blue) : Colour (0xff2a2e36));
        g.drawLine ({ c.getPointOnCircumference (179, a), c.getPointOnCircumference (192, a) }, 4.0f);
    }

    // Medidor de reducción de ganancia (0 a 20 dB)
    juce::Rectangle<float> meter (432, 58, 160, 62);
    g.setColour (Colour (0xff0b0c0f)); g.fillRoundedRectangle (meter, 8);
    const float a = (juce::jlimit (0.0f, 20.0f, gr) / 20.0f - 0.5f) * 1.8f;
    g.setColour (red); g.drawLine ({ { 512, 116 }, juce::Point<float> (512, 116).getPointOnCircumference (50, a) }, 2.0f);
    g.setColour (silver); g.setFont (13.0f);
    g.drawText ("GR " + juce::String (gr, 1) + " dB", meter.toNearestInt(), juce::Justification::topLeft);

    for (int m = 0; m < 2; ++m)
    {
        const float x = m == 0 ? 292.0f : 720.0f, level = m == 0 ? in : out;
        g.setColour (Colour (0xff0b0c0f)); g.fillRect (x, 150.0f, 12.0f, 330.0f);
        g.setColour (level > 0.95f ? red : blue); g.fillRect (x, 480 - 330 * level, 12.0f, 330 * level);
        g.setColour (silver); g.drawText (m == 0 ? "IN" : "OUT", (int) x - 10, 482, 32, 18, juce::Justification::centred);
    }
}
