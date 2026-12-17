#include "PluginProcessor.h"
#include "PluginEditor.h"

LaPautaDelayProcessor::LaPautaDelayProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "LaPautaDelay", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout LaPautaDelayProcessor::createLayout()
{
    using Range = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto number = [&layout] (const char* id, const char* name, Range range, float def, const char* unit)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto toggle = [&layout] (const char* id, const char* name)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, false));
    };
    auto choice = [&layout] (const char* id, const char* name, const juce::StringArray& items, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    };
    auto skewed = [] (float lo, float hi, float step, float centre)
    {
        Range r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    };

    juce::StringArray notes;
    for (auto* n : timing::noteNames)
        notes.add (n);

    choice ("sync", "Sync", { "BPM", "Host", "MS" }, 1);
    number ("bpm", "BPM", Range (20.0f, 300.0f, 0.1f), 120.0f, "BPM");
    number ("time", "Time L", skewed (1.0f, 2000.0f, 0.1f, 350.0f), 350.0f, "ms");
    number ("timeR", "Time R", skewed (1.0f, 2000.0f, 0.1f, 350.0f), 500.0f, "ms");
    choice ("note", "Note L", notes, 12);
    choice ("noteR", "Note R", notes, 10);
    toggle ("dual", "Dual");
    toggle ("pingpong", "Ping Pong");
    number ("feedback", "Feedback", Range (0.0f, 95.0f, 0.1f), 35.0f, "%");
    number ("mix", "Dry/Wet", Range (0.0f, 100.0f, 0.1f), 30.0f, "%");
    number ("hipass", "HiPass", skewed (20.0f, 20000.0f, 1.0f, 640.0f), 20.0f, "Hz");
    number ("lopass", "LoPass", skewed (20.0f, 20000.0f, 1.0f, 640.0f), 20000.0f, "Hz");
    toggle ("link", "Filter Link");
    number ("depth", "Mod Depth", Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
    number ("rate", "Mod Rate", skewed (0.1f, 20.0f, 0.01f, 1.5f), 1.0f, "Hz");
    toggle ("lofi", "LoFi");
    choice ("analog", "Analog", { "Off", "1", "2", "3", "4" }, 0);
    number ("output", "Output", Range (-18.0f, 18.0f, 0.1f), 0.0f, "dB");
    toggle ("invl", "Phase L");
    toggle ("invr", "Phase R");
    return layout;
}

float LaPautaDelayProcessor::getTimeMs (bool right) const
{
    const bool useRight = right && value ("dual") > 0.5f;
    const int mode = static_cast<int> (value ("sync"));

    if (mode == 2)
        return value (useRight ? "timeR" : "time");

    const float host = hostBpm.load();
    const double bpm = (mode == 1 && host > 0.0f) ? host : value ("bpm");
    return static_cast<float> (timing::noteToMs (static_cast<int> (value (useRight ? "noteR" : "note")), bpm));
}

void LaPautaDelayProcessor::setValue (const char* id, float plain)
{
    if (auto* p = state.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
        p->endChangeGesture();
    }
}

void LaPautaDelayProcessor::tap (double nowMs)
{
    const double interval = tapTempo.tap (nowMs);
    if (interval <= 0.0)
        return;

    if (static_cast<int> (value ("sync")) == 2)
    {
        setValue ("time", static_cast<float> (interval));
    }
    else
    {
        setValue ("sync", 0.0f);
        setValue ("bpm", static_cast<float> (60000.0 / interval));
    }
}

void LaPautaDelayProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, timing::maxSeconds);
}

void LaPautaDelayProcessor::reset()
{
    engine.reset();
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
    if (buffer.getNumChannels() == 0 || buffer.getNumSamples() == 0)
        return;

    if (auto* head = getPlayHead())
        if (auto position = head->getPosition())
            if (auto bpm = position->getBpm())
                hostBpm = static_cast<float> (*bpm);

    DelayEngine::Params p;
    p.timeL = getTimeMs (false);
    p.timeR = getTimeMs (true);
    p.feedback = value ("feedback") * 0.01f;
    p.mix = value ("mix") * 0.01f;
    p.hipass = value ("hipass");
    p.lopass = value ("lopass");
    p.depth = value ("depth") * 0.01f;
    p.rate = value ("rate");
    p.outputGain = juce::Decibels::decibelsToGain (value ("output"));
    p.analog = static_cast<int> (value ("analog"));
    p.lofi = value ("lofi") > 0.5f;
    p.pingPong = value ("pingpong") > 0.5f;
    p.invertL = value ("invl") > 0.5f;
    p.invertR = value ("invr") > 0.5f;
    engine.setParameters (p);

    engine.process (buffer.getWritePointer (0),
                    buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr,
                    buffer.getNumSamples());

    peak = juce::jmax (peak.load(), buffer.getMagnitude (0, buffer.getNumSamples()));
}

double LaPautaDelayProcessor::getTailLengthSeconds() const
{
    double seconds = juce::jmax (getTimeMs (false), getTimeMs (true)) * 0.001;
    if (value ("pingpong") > 0.5f)
        seconds *= 2.0;
    const double gain = value ("feedback") * 0.01;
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
