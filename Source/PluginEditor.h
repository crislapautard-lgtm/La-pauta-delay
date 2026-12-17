#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class LaPautaDelayEditor : public juce::AudioProcessorEditor
{
public:
    explicit LaPautaDelayEditor (LaPautaDelayProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    Knob knobs[3];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaDelayEditor)
};
