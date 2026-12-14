#include <juce_gui_extra/juce_gui_extra.h>

#include <iostream>

#include "PluginEditor.h"
#include "PluginProcessor.h"

namespace
{
class PreviewApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "SmallStonePreview"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override           { return true; }

    void initialise (const juce::String&) override
    {
        int width = 900;
        int height = 1125;
        juce::File output = juce::File::getCurrentWorkingDirectory()
                                .getChildFile ("smallstone-preview.png");

        const auto args = getCommandLineParameterArray();

        bool colour = false;
        bool bypassed = false;
        float rate = -1.0f;

        for (int i = 0; i < args.size(); ++i)
        {
            if (args[i] == "--output" && i + 1 < args.size())
                output = juce::File::getCurrentWorkingDirectory().getChildFile (args[++i]);
            else if (args[i] == "--width" && i + 1 < args.size())
                width = juce::jlimit (200, 4096, args[++i].getIntValue());
            else if (args[i] == "--height" && i + 1 < args.size())
                height = juce::jlimit (200, 4096, args[++i].getIntValue());
            else if (args[i] == "--colour" || args[i] == "--color")
                colour = true;
            else if (args[i] == "--bypass")
                bypassed = true;
            else if (args[i] == "--rate" && i + 1 < args.size())
                rate = args[++i].getFloatValue();
        }

        onctom::SmallStoneAudioProcessor processor;

        if (colour)
            processor.apvts.getParameter (onctom::ParamIDs::colour)
                ->setValueNotifyingHost (1.0f);

        if (bypassed)
            processor.apvts.getParameter (onctom::ParamIDs::bypass)
                ->setValueNotifyingHost (1.0f);

        if (rate > 0.0f)
        {
            const auto range = onctom::SmallStoneAudioProcessor::getRateRange();
            const auto clamped = juce::jlimit (range.start, range.end, rate);
            processor.apvts.getParameter (onctom::ParamIDs::rate)
                ->setValueNotifyingHost (range.convertTo0to1 (clamped));
        }

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

        if (editor == nullptr)
        {
            setApplicationReturnValue (1);
            quit();
            return;
        }

        editor->setSize (width, height);
        editor->setVisible (true);

        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);

        output.deleteFile();
        output.create();
        std::unique_ptr<juce::FileOutputStream> stream (output.createOutputStream());

        if (stream == nullptr)
        {
            setApplicationReturnValue (1);
            quit();
            return;
        }

        juce::PNGImageFormat png;
        const auto success = png.writeImageToStream (image, *stream);
        stream->flush();

        std::cout << "Rendered " << image.getWidth() << "x" << image.getHeight()
                  << " -> " << output.getFullPathName() << std::endl;

        setApplicationReturnValue (success ? 0 : 1);
        quit();
    }

    void shutdown() override {}
    void systemRequestedQuit() override { quit(); }
};
}

START_JUCE_APPLICATION (PreviewApplication)
