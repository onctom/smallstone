#include "PluginEditor.h"
#include "gui/PedalLook.h"

namespace onctom
{
SmallStoneAudioProcessorEditor::SmallStoneAudioProcessorEditor (SmallStoneAudioProcessor& processorToUse)
    : AudioProcessorEditor (&processorToUse),
      panel (processorToUse)
{
    setOpaque (true);
    addAndMakeVisible (panel);

    setResizable (true, true);
    setResizeLimits (432, 540, 1440, 1800);

    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio (look::designWidth / look::designHeight);

    setSize (612, 765);
}

void SmallStoneAudioProcessorEditor::paint (juce::Graphics& g)
{
    // A dark, warm photographic backdrop; the pedal itself casts its own
    // shadow, so the background only needs to sit quietly behind it.
    juce::ColourGradient backdrop (juce::Colour (0xff2b241c),
                                   0.0f, 0.0f,
                                   juce::Colour (0xff0c0a08),
                                   0.0f, (float) getHeight(),
                                   false);
    backdrop.addColour (0.55, juce::Colour (0xff17120e));
    g.setGradientFill (backdrop);
    g.fillRect (getLocalBounds());

    juce::ColourGradient glow (juce::Colour (0x1ffff0d0),
                               (float) getWidth() * 0.5f,
                               (float) getHeight() * 0.18f,
                               juce::Colours::transparentBlack,
                               (float) getWidth() * 0.5f,
                               (float) getHeight() * 0.9f,
                               true);
    g.setGradientFill (glow);
    g.fillRect (getLocalBounds());
}

void SmallStoneAudioProcessorEditor::resized()
{
    const auto availableWidth = (float) getWidth();
    const auto availableHeight = (float) getHeight();

    const auto scale = juce::jmin (availableWidth / look::designWidth,
                                   availableHeight / look::designHeight);

    const auto offsetX = (availableWidth - look::designWidth * scale) * 0.5f;
    const auto offsetY = (availableHeight - look::designHeight * scale) * 0.5f;

    panel.setBounds (0, 0, (int) look::designWidth, (int) look::designHeight);
    panel.setTransform (juce::AffineTransform::scale (scale)
                            .translated (offsetX, offsetY));
}

} // namespace onctom
