#include "PluginProcessor.h"
#include "PluginEditor.h"

LaPautaDelayProcessor::LaPautaDelayProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "LaPautaDelay", createLayout())
{
    time = state.getRawParameterValue ("time");
    feedback = state.getRawParameterValue ("feedback");
    mix = state.getRawParameterValue ("mix");
}

juce::AudioProcessorValueTreeState::ParameterLayout LaPautaDelayProcessor::createLayout()
{
    using Float = juce::AudioParameterFloat;
    juce::NormalisableRange<float> timeRange (1.0f, 2000.0f, 0.1f);
    timeRange.setSkewForCentre (350.0f);

    return { std::make_unique<Float> (juce::ParameterID { "time", 1 }, "Time", timeRange, 350.0f,
                                      juce::AudioParameterFloatAttributes().withLabel ("ms")),
             std::make_unique<Float> (juce::ParameterID { "feedback", 1 }, "Feedback",
                                      juce::NormalisableRange<float> (0.0f, 95.0f, 0.1f), 35.0f,
                                      juce::AudioParameterFloatAttributes().withLabel ("%")),
             std::make_unique<Float> (juce::ParameterID { "mix", 1 }, "Dry/Wet",
                                      juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f,
                                      juce::AudioParameterFloatAttributes().withLabel ("%")) };
}

void LaPautaDelayProcessor::prepareToPlay (double sampleRate, int)
{
    for (auto& line : lines)
        line.prepare (sampleRate, 2.0);
}

void LaPautaDelayProcessor::reset()
{
    for (auto& line : lines)
        line.reset();
}

bool LaPautaDelayProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void LaPautaDelayProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (2, buffer.getNumChannels());

    for (int ch = 0; ch < channels; ++ch)
    {
        lines[ch].setParameters (time->load(), feedback->load() * 0.01f, mix->load() * 0.01f);
        auto* data = buffer.getWritePointer (ch);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
            data[i] = lines[ch].process (data[i]);
    }
}

double LaPautaDelayProcessor::getTailLengthSeconds() const
{
    const double seconds = time->load() * 0.001;
    const double gain = feedback->load() * 0.01;
    // Tiempo hasta que los ecos caen 60 dB
    return gain > 0.001 ? seconds * (1.0 + std::log (0.001) / std::log (gain)) : seconds;
}

void LaPautaDelayProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void LaPautaDelayProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* LaPautaDelayProcessor::createEditor()
{
    return new LaPautaDelayEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LaPautaDelayProcessor();
}
