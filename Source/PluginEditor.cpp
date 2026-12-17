#include "PluginEditor.h"

namespace
{
    const juce::Colour background (0xff12161c), accent (0xff35d0ba), text (0xffe8ecf1);
}

LaPautaDelayEditor::LaPautaDelayEditor (LaPautaDelayProcessor& p) : AudioProcessorEditor (p)
{
    const char* ids[] = { "time", "feedback", "mix" };
    const char* names[] = { "TIME", "FEEDBACK", "DRY / WET" };
    const char* units[] = { " ms", " %", " %" };

    for (int i = 0; i < 3; ++i)
    {
        auto& k = knobs[i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
        k.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        k.slider.setColour (juce::Slider::thumbColourId, text);
        k.slider.setColour (juce::Slider::textBoxTextColourId, text);
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (k.slider);

        k.label.setText (names[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setColour (juce::Label::textColourId, text);
        addAndMakeVisible (k.label);

        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.state, ids[i], k.slider);
        k.slider.setTextValueSuffix (units[i]);
        k.slider.updateText();
    }

    setSize (480, 240);
}

void LaPautaDelayEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (accent);
    g.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
    g.drawText ("LA PAUTA DELAY", getLocalBounds().removeFromTop (56), juce::Justification::centred);
}

void LaPautaDelayEditor::resized()
{
    auto area = getLocalBounds().reduced (20).withTrimmedTop (40);
    const int width = area.getWidth() / 3;

    for (auto& k : knobs)
    {
        auto column = area.removeFromLeft (width);
        k.label.setBounds (column.removeFromTop (22));
        k.slider.setBounds (column);
    }
}
