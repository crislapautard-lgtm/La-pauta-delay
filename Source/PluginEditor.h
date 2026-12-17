#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// Aspecto clasico: madera, marfil y perillas de baquelita
class PautaLook : public juce::LookAndFeel_V4
{
public:
    PautaLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
};

// Todo se dibuja a 820x456; el editor solo escala este panel
class DelayPanel : public juce::Component, private juce::Timer
{
public:
    explicit DelayPanel (LaPautaDelayProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
    };

    struct Toggle
    {
        juce::TextButton button;
        std::unique_ptr<APVTS::ButtonAttachment> attachment;
    };

    struct Choice
    {
        juce::ComboBox box;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };

    void timerCallback() override;
    void paintMeter (juce::Graphics&, juce::Rectangle<float>);
    void addKnob (Knob&, const char* id, const juce::String& name, const juce::String& suffix);
    void addToggle (Toggle&, const char* id, const juce::String& name);
    void addChoice (Choice&, const char* id);
    void applyPreset (int index);
    void linkFilters (juce::Slider& moved, juce::Slider& other, double& last);
    void updateTimeControls();

    LaPautaDelayProcessor& processor;
    Knob timeL, timeR, noteL, noteR, bpm, feedback, mix, output, depth, rate, hipass, lopass;
    Toggle dual, pingPong, link, lofi, invL, invR;
    Choice sync, analog;
    juce::ComboBox presets;
    juce::TextButton tapButton { "TAP" };
    juce::String displayL, displayR, displayMode;
    double lastHipass = 0.0, lastLopass = 0.0;
    float level = 0.0f;
};

class LaPautaDelayEditor : public juce::AudioProcessorEditor
{
public:
    explicit LaPautaDelayEditor (LaPautaDelayProcessor&);
    ~LaPautaDelayEditor() override;
    void resized() override;

private:
    PautaLook look;
    DelayPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaDelayEditor)
};
