#include "PluginEditor.h"

namespace
{
    constexpr int panelWidth = 780, panelHeight = 400;
    const juce::Colour background (0xff12161c), card (0xff1b222c), accent (0xff35d0ba),
                       text (0xffe8ecf1), dim (0xff8b96a5);

    struct Preset
    {
        const char* name;
        int sync, note, noteR;
        float time, feedback, mix, hipass, lopass, depth, rate;
        bool dual, pingPong, lofi;
        int analog;
    };

    const Preset factory[] = {
        { "Slapback",        2, 12, 10, 110.0f, 12.0f, 28.0f, 150.0f,  7000.0f,  0.0f, 1.0f, false, false, false, 2 },
        { "Voz 1/4",         1, 12, 10, 350.0f, 30.0f, 20.0f, 250.0f,  5000.0f,  0.0f, 1.0f, false, false, false, 1 },
        { "Ping Pong 1/8D",  1, 10, 10, 350.0f, 45.0f, 30.0f, 200.0f,  8000.0f,  0.0f, 1.0f, false, true,  false, 0 },
        { "Dual ancho",      1,  9, 10, 350.0f, 35.0f, 28.0f, 180.0f,  9000.0f, 10.0f, 0.6f, true,  false, false, 0 },
        { "Cinta",           2, 12, 10, 380.0f, 55.0f, 30.0f, 120.0f,  3500.0f, 25.0f, 0.8f, false, false, false, 3 },
        { "LoFi",            1,  9, 10, 250.0f, 45.0f, 35.0f, 400.0f,  3000.0f, 15.0f, 2.0f, false, false, true,  2 },
    };
}

PautaLook::PautaLook()
{
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, dim);
    setColour (juce::TextButton::buttonColourId, card.brighter (0.15f));
    setColour (juce::TextButton::buttonOnColourId, accent);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, background);
    setColour (juce::ComboBox::backgroundColourId, card.brighter (0.15f));
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::PopupMenu::backgroundColourId, card);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
    setColour (juce::PopupMenu::highlightedTextColourId, background);
}

void PautaLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                  float startAngle, float endAngle, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto centre = area.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;

    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, radius - 2, radius - 2, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (centre.x, centre.y, radius - 2, radius - 2, 0.0f, startAngle, angle, true);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.strokePath (track, juce::PathStrokeType (4.0f));
    g.setColour (accent.withMultipliedAlpha (alpha));
    g.strokePath (value, juce::PathStrokeType (4.0f));

    const float body = radius * 0.72f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a4554), centre.x, centre.y - body,
                                             juce::Colour (0xff1f2630), centre.x, centre.y + body, false));
    g.fillEllipse (centre.x - body, centre.y - body, body * 2, body * 2);

    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -body + 3.0f, 4.0f, body * 0.45f, 2.0f);
    g.setColour (text.withMultipliedAlpha (alpha));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

DelayPanel::DelayPanel (LaPautaDelayProcessor& p) : processor (p)
{
    addKnob (timeL, "time", "TIME L", " ms");
    addKnob (timeR, "timeR", "TIME R", " ms");
    addKnob (noteL, "note", "FIGURA L", "");
    addKnob (noteR, "noteR", "FIGURA R", "");
    addKnob (bpm, "bpm", "BPM", "");
    addKnob (feedback, "feedback", "FEEDBACK", " %");
    addKnob (mix, "mix", "DRY / WET", " %");
    addKnob (output, "output", "OUTPUT", " dB");
    addKnob (depth, "depth", "DEPTH", " %");
    addKnob (rate, "rate", "RATE", " Hz");
    addKnob (hipass, "hipass", "HIPASS", " Hz");
    addKnob (lopass, "lopass", "LOPASS", " Hz");

    addToggle (dual, "dual", "DUAL");
    addToggle (pingPong, "pingpong", "PING PONG");
    addToggle (link, "link", "LINK");
    addToggle (lofi, "lofi", "LOFI");
    addToggle (invL, "invl", juce::String::fromUTF8 ("\xc3\x98 L"));
    addToggle (invR, "invr", juce::String::fromUTF8 ("\xc3\x98 R"));
    addChoice (sync, "sync");
    addChoice (analog, "analog");

    for (int i = 0; i < juce::numElementsInArray (factory); ++i)
        presets.addItem (factory[i].name, i + 1);
    presets.setTextWhenNothingSelected ("Presets");
    presets.onChange = [this] { applyPreset (presets.getSelectedId() - 1); };
    addAndMakeVisible (presets);

    tapButton.setTriggeredOnMouseDown (true);
    tapButton.onClick = [this] { processor.tap (juce::Time::getMillisecondCounterHiRes()); };
    addAndMakeVisible (tapButton);

    lastHipass = hipass.slider.getValue();
    lastLopass = lopass.slider.getValue();
    hipass.slider.onValueChange = [this] { linkFilters (hipass.slider, lopass.slider, lastHipass); };
    lopass.slider.onValueChange = [this] { linkFilters (lopass.slider, hipass.slider, lastLopass); };

    setSize (panelWidth, panelHeight);
    timerCallback();
    startTimerHz (30);
}

void DelayPanel::addKnob (Knob& k, const char* id, const juce::String& name, const juce::String& suffix)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);
    addAndMakeVisible (k.slider);
    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    addAndMakeVisible (k.label);
    k.attachment = std::make_unique<APVTS::SliderAttachment> (processor.state, id, k.slider);
    k.slider.setTextValueSuffix (suffix);
    k.slider.updateText();
}

void DelayPanel::addToggle (Toggle& t, const char* id, const juce::String& name)
{
    t.button.setButtonText (name);
    t.button.setClickingTogglesState (true);
    addAndMakeVisible (t.button);
    t.attachment = std::make_unique<APVTS::ButtonAttachment> (processor.state, id, t.button);
}

void DelayPanel::addChoice (Choice& c, const char* id)
{
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (processor.state.getParameter (id)))
        c.box.addItemList (param->choices, 1);
    c.box.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (c.box);
    c.attachment = std::make_unique<APVTS::ComboBoxAttachment> (processor.state, id, c.box);
}

void DelayPanel::applyPreset (int index)
{
    if (index < 0 || index >= juce::numElementsInArray (factory))
        return;

    const auto& f = factory[index];
    auto set = [this] (const char* id, float plain)
    {
        if (auto* param = processor.state.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (plain));
            param->endChangeGesture();
        }
    };

    set ("link", 0.0f);
    set ("sync", (float) f.sync);
    set ("note", (float) f.note);
    set ("noteR", (float) f.noteR);
    set ("time", f.time);
    set ("feedback", f.feedback);
    set ("mix", f.mix);
    set ("hipass", f.hipass);
    set ("lopass", f.lopass);
    set ("depth", f.depth);
    set ("rate", f.rate);
    set ("dual", f.dual ? 1.0f : 0.0f);
    set ("pingpong", f.pingPong ? 1.0f : 0.0f);
    set ("lofi", f.lofi ? 1.0f : 0.0f);
    set ("analog", (float) f.analog);
}

// Con LINK, al arrastrar un filtro el otro se mueve en la misma proporcion
void DelayPanel::linkFilters (juce::Slider& moved, juce::Slider& other, double& last)
{
    const double now = moved.getValue();
    if (link.button.getToggleState() && moved.isMouseButtonDown() && last > 0.0)
        other.setValue (other.getValue() * now / last, juce::sendNotificationSync);
    last = now;
}

void DelayPanel::updateTimeControls()
{
    const bool milliseconds = sync.box.getSelectedId() == 3;
    const bool isDual = dual.button.getToggleState();

    for (auto* k : { &timeL, &timeR })
    {
        k->slider.setVisible (milliseconds);
        k->label.setVisible (milliseconds);
    }
    for (auto* k : { &noteL, &noteR })
    {
        k->slider.setVisible (! milliseconds);
        k->label.setVisible (! milliseconds);
    }
    timeR.slider.setEnabled (isDual);
    noteR.slider.setEnabled (isDual);
    bpm.slider.setEnabled (sync.box.getSelectedId() == 1);
}

void DelayPanel::timerCallback()
{
    updateTimeControls();
    displayL = juce::String (processor.getTimeMs (false), 1) + " ms";
    displayR = juce::String (processor.getTimeMs (true), 1) + " ms";
    displayMode = sync.box.getText();
    level = juce::jmax (processor.readPeak(), level * 0.85f);
    repaint();
}

void DelayPanel::paint (juce::Graphics& g)
{
    g.fillAll (background);

    g.setColour (accent);
    g.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
    g.drawText ("LA PAUTA DELAY", 20, 10, 320, 36, juce::Justification::centredLeft);

    g.setColour (card);
    for (auto r : { juce::Rectangle<int> (10, 54, 500, 198), juce::Rectangle<int> (520, 54, 250, 198),
                    juce::Rectangle<int> (10, 260, 210, 130), juce::Rectangle<int> (230, 260, 280, 130),
                    juce::Rectangle<int> (520, 260, 250, 130) })
        g.fillRoundedRectangle (r.toFloat(), 8.0f);

    // Pantalla de tiempos
    const juce::Rectangle<int> screen (148, 66, 224, 62);
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (screen.toFloat(), 6.0f);
    g.setColour (dim);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText ("L", screen.getX() + 8, screen.getY() + 4, 20, 16, juce::Justification::left);
    g.drawText ("R", screen.getRight() - 28, screen.getY() + 4, 20, 16, juce::Justification::right);
    g.drawText (displayMode, screen.getX(), screen.getY() + 4, screen.getWidth(), 16, juce::Justification::centred);
    g.setColour (accent);
    g.setFont (juce::Font (juce::FontOptions (19.0f, juce::Font::bold)));
    g.drawText (displayL, screen.getX() + 8, screen.getY() + 26, 104, 26, juce::Justification::left);
    g.drawText (displayR, screen.getRight() - 112, screen.getY() + 26, 104, 26, juce::Justification::right);

    g.setColour (dim);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("MODULACION", 10, 370, 210, 16, juce::Justification::centred);
    g.drawText ("FILTROS", 230, 370, 280, 16, juce::Justification::centred);
    g.drawText ("ANALOG", 624, 326, 80, 16, juce::Justification::centred);

    // Medidor de salida (-48 a 0 dB)
    const juce::Rectangle<float> meter (748.0f, 66.0f, 10.0f, 174.0f);
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (meter, 3.0f);
    const float db = juce::Decibels::gainToDecibels (level, -48.0f);
    const float amount = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    g.setColour (level >= 1.0f ? juce::Colours::orangered : accent);
    g.fillRoundedRectangle (meter.withTop (meter.getBottom() - meter.getHeight() * amount), 3.0f);
}

void DelayPanel::resized()
{
    auto place = [] (Knob& k, int x, int y, int w, int h)
    {
        k.label.setBounds (x, y, w, 18);
        k.slider.setBounds (x, y + 18, w, h - 18);
    };

    presets.setBounds (590, 14, 180, 28);

    place (timeL, 16, 62, 124, 138);
    place (noteL, 16, 62, 124, 138);
    place (timeR, 380, 62, 124, 138);
    place (noteR, 380, 62, 124, 138);

    sync.box.setBounds (148, 136, 108, 28);
    tapButton.setBounds (264, 136, 108, 28);
    place (bpm, 215, 168, 90, 82);

    invL.button.setBounds (16, 212, 40, 28);
    pingPong.button.setBounds (62, 212, 110, 28);
    dual.button.setBounds (348, 212, 110, 28);
    invR.button.setBounds (464, 212, 40, 28);

    place (feedback, 528, 62, 130, 180);
    place (mix, 658, 62, 84, 90);
    place (output, 658, 154, 84, 90);

    place (depth, 16, 264, 96, 106);
    place (rate, 118, 264, 96, 106);
    place (hipass, 236, 264, 100, 106);
    link.button.setBounds (342, 304, 56, 26);
    place (lopass, 404, 264, 100, 106);

    lofi.button.setBounds (536, 308, 80, 30);
    analog.box.setBounds (624, 296, 80, 28);
}

LaPautaDelayEditor::LaPautaDelayEditor (LaPautaDelayProcessor& p)
    : AudioProcessorEditor (p), panel (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (panelWidth * 3 / 4, panelHeight * 3 / 4, panelWidth * 2, panelHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) panelWidth / panelHeight);
    setSize (panelWidth, panelHeight);
}

LaPautaDelayEditor::~LaPautaDelayEditor()
{
    setLookAndFeel (nullptr);
}

void LaPautaDelayEditor::resized()
{
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / panelWidth));
}
