#include "../Source/PluginProcessor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    LaPautaDelayProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    if (argc > 2)
        for (auto* id : { "sync", "dual" })
            processor.state.getParameter (id)->setValueNotifyingHost (1.0f);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    juce::File file (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
    file.deleteFile();
    juce::FileOutputStream stream (file);
    return juce::PNGImageFormat().writeImageToStream (image, stream) ? 0 : 1;
}
