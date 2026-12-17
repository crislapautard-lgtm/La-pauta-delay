#include "PluginEditor.h"

namespace
{
    constexpr int panelWidth = 820, panelHeight = 456;
    constexpr int originX = 20, originY = 52;   // zona de controles dentro del marco
    // Paleta clasica: nogal, marfil, baquelita, laton y ambar
    const juce::Colour ivory (0xffe9dfc6), ivoryDark (0xffd3c5a2), ink (0xff2e2418),
                       brass (0xffa8813a), bakelite (0xff17130f), amber (0xffffb347),
                       wine (0xff7c2a1e), walnut (0xff5a351d), walnutDark (0xff2c180c);

    juce::Font serif (float height, int style = juce::Font::bold)
    {
        return juce::Font (juce::FontOptions ("Georgia", height, style));
    }

    void screw (juce::Graphics& g, float x, float y)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2efe8), x - 4, y - 4,
                                                 juce::Colour (0xff6d675c), x + 5, y + 5, true));
        g.fillEllipse (x - 6, y - 6, 12, 12);
        g.setColour (ink.withAlpha (0.8f));
        g.drawLine (x - 4, y + 3, x + 4, y - 3, 1.6f);
    }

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
    setColour (juce::Slider::textBoxTextColourId, ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, ink);
    setColour (juce::TextButton::buttonColourId, ivory);
    setColour (juce::TextButton::buttonOnColourId, amber);
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, ink);
    setColour (juce::ComboBox::backgroundColourId, bakelite);
    setColour (juce::ComboBox::textColourId, ivory);
    setColour (juce::ComboBox::arrowColourId, brass);
    setColour (juce::ComboBox::outlineColourId, brass);
    setColour (juce::PopupMenu::backgroundColourId, bakelite);
    setColour (juce::PopupMenu::textColourId, ivory);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, brass);
    setColour (juce::PopupMenu::highlightedTextColourId, bakelite);
}

juce::Font PautaLook::getTextButtonFont (juce::TextButton&, int) { return serif (13.0f); }
juce::Font PautaLook::getComboBoxFont (juce::ComboBox&) { return serif (14.0f); }

void PautaLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                  float startAngle, float endAngle, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float alpha = s.isEnabled() ? 1.0f : 0.4f;

    // Escala grabada alrededor
    g.setColour (ink.withMultipliedAlpha (alpha));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * (float) i / 10.0f;
        const float inner = radius * (i % 5 == 0 ? 0.84f : 0.89f);
        g.drawLine ({ c.getPointOnCircumference (inner, a), c.getPointOnCircumference (radius, a) },
                    i % 5 == 0 ? 1.8f : 1.0f);
    }

    const float body = radius * 0.76f;
    g.setColour (juce::Colours::black.withAlpha (0.35f * alpha));
    g.fillEllipse (c.x - body + 2, c.y - body + 4, body * 2, body * 2);

    // Cuerpo de baquelita con borde estriado
    juce::Path grip;
    grip.addStar (c, 28, body * 0.93f, body, angle);
    g.setColour (bakelite.withMultipliedAlpha (alpha));
    g.fillPath (grip);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4038).withMultipliedAlpha (alpha), c.x - body, c.y - body,
                                             bakelite.withMultipliedAlpha (alpha), c.x + body * 0.6f, c.y + body * 0.6f, true));
    g.fillEllipse (c.x - body * 0.86f, c.y - body * 0.86f, body * 1.72f, body * 1.72f);

    // Tapa de aluminio
    const float cap = body * 0.55f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6f3ec).withMultipliedAlpha (alpha), c.x - cap, c.y - cap,
                                             juce::Colour (0xff8d877b).withMultipliedAlpha (alpha), c.x + cap, c.y + cap, false));
    g.fillEllipse (c.x - cap, c.y - cap, cap * 2, cap * 2);

    g.setColour (wine.withMultipliedAlpha (alpha));
    g.drawLine ({ c.getPointOnCircumference (cap * 0.15f, angle), c.getPointOnCircumference (body * 0.84f, angle) },
                juce::jmax (2.5f, body * 0.09f));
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
    k.label.setFont (serif (13.0f));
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
    // Aguja del vumetro: sube rapido y cae con suavidad
    const float peak = processor.readPeak();
    level += (peak - level) * (peak > level ? 0.6f : 0.12f);
    repaint();
}

void DelayPanel::paint (juce::Graphics& g)
{
    // Marco de nogal con vetas
    g.setGradientFill (juce::ColourGradient (walnut, 0, 0, walnutDark, 0, (float) panelHeight, false));
    g.fillAll();
    juce::Random grain (7);
    for (int i = 0; i < 160; ++i)
    {
        const float y = grain.nextFloat() * panelHeight;
        juce::Path vein;
        vein.startNewSubPath (0, y);
        vein.cubicTo (260, y + grain.nextFloat() * 14 - 7, 540, y + grain.nextFloat() * 14 - 7,
                      (float) panelWidth, y + grain.nextFloat() * 10 - 5);
        g.setColour ((i % 3 == 0 ? juce::Colour (0xff8a5a30) : juce::Colours::black).withAlpha (0.18f));
        g.strokePath (vein, juce::PathStrokeType (0.6f + grain.nextFloat() * 1.6f));
    }

    // Placa de aluminio color marfil, cepillada
    const juce::Rectangle<float> face (18.0f, 8.0f, panelWidth - 36.0f, panelHeight - 16.0f);
    g.setGradientFill (juce::ColourGradient (ivory, 0, face.getY(), ivoryDark, 0, face.getBottom(), false));
    g.fillRoundedRectangle (face, 6.0f);
    for (float y = face.getY() + 2; y < face.getBottom() - 2; y += 2.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (grain.nextFloat() * 0.16f));
        g.drawHorizontalLine ((int) y, face.getX() + 3, face.getRight() - 3);
    }
    g.setColour (brass);
    g.drawRoundedRectangle (face.reduced (1.0f), 6.0f, 2.0f);

    for (float x : { 9.0f, panelWidth - 9.0f })
        for (float y : { 20.0f, panelHeight - 20.0f })
            screw (g, x, y);

    // Cabecera
    g.setColour (ink);
    g.setFont (serif (30.0f));
    g.drawText ("La Pauta", 38, 14, 200, 34, juce::Justification::centredLeft);
    g.setColour (wine);
    g.setFont (serif (14.0f, juce::Font::italic));
    g.drawText ("D E L A Y   D E   E S T U D I O", 39, 46, 260, 16, juce::Justification::centredLeft);
    paintMeter (g, { 330.0f, 14.0f, 160.0f, 56.0f });

    g.addTransform (juce::AffineTransform::translation ((float) originX, (float) originY));

    // Secciones grabadas
    for (auto r : { juce::Rectangle<int> (10, 26, 500, 226), juce::Rectangle<int> (520, 26, 250, 226),
                    juce::Rectangle<int> (10, 258, 210, 132), juce::Rectangle<int> (230, 258, 280, 132),
                    juce::Rectangle<int> (520, 258, 250, 132) })
    {
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawRoundedRectangle (r.toFloat().translated (0, 1.0f), 8.0f, 1.0f);
        g.setColour (ink.withAlpha (0.45f));
        g.drawRoundedRectangle (r.toFloat(), 8.0f, 1.0f);
    }

    // Pantalla ambar de tiempos
    const juce::Rectangle<int> screen (148, 56, 224, 72);
    g.setColour (brass);
    g.fillRoundedRectangle (screen.expanded (4).toFloat(), 8.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1a08), 0, (float) screen.getY(),
                                             bakelite, 0, (float) screen.getBottom(), false));
    g.fillRoundedRectangle (screen.toFloat(), 5.0f);
    g.setColour (amber.withAlpha (0.65f));
    g.setFont (serif (12.0f));
    g.drawText ("L", screen.getX() + 10, screen.getY() + 6, 20, 16, juce::Justification::left);
    g.drawText ("R", screen.getRight() - 30, screen.getY() + 6, 20, 16, juce::Justification::right);
    g.drawText (displayMode, screen.getX(), screen.getY() + 6, screen.getWidth(), 16, juce::Justification::centred);
    g.setColour (amber);
    g.setFont (serif (19.0f));
    g.drawText (displayL, screen.getX() + 8, screen.getY() + 32, 104, 28, juce::Justification::left);
    g.drawText (displayR, screen.getRight() - 112, screen.getY() + 32, 104, 28, juce::Justification::right);

    g.setColour (wine);
    g.setFont (serif (12.0f));
    g.drawText (juce::String::fromUTF8 ("MODULACI\xc3\x93N"), 10, 372, 210, 16, juce::Justification::centred);
    g.drawText ("FILTROS", 230, 372, 280, 16, juce::Justification::centred);
    g.drawText (juce::String::fromUTF8 ("CAR\xc3\x81""CTER"), 520, 266, 250, 16, juce::Justification::centred);
    g.setColour (ink);
    g.drawText ("ANALOG", 650, 340, 80, 16, juce::Justification::centred);
}

// Vumetro de aguja, de -30 a +3 dB
void DelayPanel::paintMeter (juce::Graphics& g, juce::Rectangle<float> box)
{
    g.setColour (bakelite);
    g.fillRoundedRectangle (box.expanded (3.0f), 7.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffff1c4), box.getCentreX(), box.getBottom(),
                                             juce::Colour (0xffe8c57c), box.getX(), box.getY(), true));
    g.fillRoundedRectangle (box, 4.0f);

    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (box.toNearestInt());
    const juce::Point<float> pivot (box.getCentreX(), box.getBottom() + 22.0f);
    auto angleFor = [] (float db) { return juce::jmap (juce::jlimit (-30.0f, 3.0f, db), -30.0f, 3.0f, -0.82f, 0.82f); };

    for (float db : { -30.0f, -20.0f, -12.0f, -7.0f, -3.0f, 0.0f, 3.0f })
    {
        const float a = angleFor (db);
        g.setColour (db >= 0.0f ? wine : ink);
        g.drawLine ({ pivot.getPointOnCircumference (58.0f, a), pivot.getPointOnCircumference (65.0f, a) }, 1.4f);
    }
    g.setColour (ink);
    g.setFont (serif (13.0f));
    g.drawText ("VU", box.withTrimmedTop (26.0f), juce::Justification::centredTop);

    const float a = angleFor (juce::Decibels::gainToDecibels (level, -30.0f));
    g.setColour (wine);
    g.drawLine ({ pivot, pivot.getPointOnCircumference (68.0f, a) }, 1.8f);
}

void DelayPanel::resized()
{
    auto place = [] (Knob& k, int x, int y, int w, int h)
    {
        k.label.setBounds (x, y, w, 18);
        k.slider.setBounds (x, y + 18, w, h - 18);
    };

    
    place (timeL, 16, 48, 124, 148);
    place (noteL, 16, 48, 124, 148);
    place (timeR, 380, 48, 124, 148);
    place (noteR, 380, 48, 124, 148);

    sync.box.setBounds (148, 140, 108, 28);
    tapButton.setBounds (264, 140, 108, 28);
    place (bpm, 215, 170, 90, 80);

    invL.button.setBounds (16, 210, 40, 30);
    pingPong.button.setBounds (62, 210, 110, 30);
    dual.button.setBounds (348, 210, 110, 30);
    invR.button.setBounds (464, 210, 40, 30);

    place (feedback, 526, 48, 138, 192);
    place (mix, 668, 40, 96, 104);
    place (output, 668, 146, 96, 104);

    place (depth, 16, 262, 96, 106);
    place (rate, 118, 262, 96, 106);
    place (hipass, 236, 262, 100, 106);
    link.button.setBounds (342, 304, 56, 26);
    place (lopass, 404, 262, 100, 106);

    lofi.button.setBounds (552, 304, 84, 32);
    analog.box.setBounds (650, 306, 80, 28);

    for (auto* child : getChildren())
        child->setBounds (child->getBounds().translated (originX, originY));

    presets.setBounds (panelWidth - 222, 28, 184, 30);
}

LaPautaDelayEditor::LaPautaDelayEditor (LaPautaDelayProcessor& p)
    : AudioProcessorEditor (p), panel (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);
    sendLookAndFeelChange();   // para que los numeros usen la tinta oscura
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
