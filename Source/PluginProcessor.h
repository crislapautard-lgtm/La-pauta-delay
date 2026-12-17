#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DelayEngine.h"
#include "Timing.h"

class LaPautaDelayProcessor : public juce::AudioProcessor
{
public:
    LaPautaDelayProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "La Pauta Delay"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Tiempo real de cada canal segun el modo (ms)
    float getTimeMs (bool right) const;
    void tap (double nowMs);
    float readPeak() { return peak.exchange (0.0f); }

    juce::AudioProcessorValueTreeState state;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float value (const char* id) const { return state.getRawParameterValue (id)->load(); }
    void setValue (const char* id, float plain);

    std::atomic<float> hostBpm { 0.0f }, peak { 0.0f };
    timing::TapTempo tapTempo;
    DelayEngine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaDelayProcessor)
};
