#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "gui/ColourSwitch.h"
#include "gui/FootSwitch.h"
#include "gui/VintageKnob.h"

namespace onctom
{
class PedalPanel final : public juce::Component
{
public:
    explicit PedalPanel (SmallStoneAudioProcessor& processorToUse);
    ~PedalPanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    class WearOverlay final : public juce::Component
    {
    public:
        WearOverlay()
        {
            setInterceptsMouseClicks (false, false);
            setOpaque (false);
        }

        void setOverlay (juce::Image newImage)
        {
            image = std::move (newImage);
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            if (image.isValid())
                g.drawImage (image, getLocalBounds().toFloat(),
                             juce::RectanglePlacement::stretchToFit);
        }

    private:
        juce::Image image;
    };

    void buildArtwork();
    void drawStaticArtwork (juce::Graphics& g, juce::Random& rng);
    void drawPedalBody (juce::Graphics& g);
    void drawScreenPrint (juce::Graphics& g, juce::Random& rng);
    void drawWordmark (juce::Graphics& g,
                       const juce::String& text,
                       float centreY,
                       float targetWidth,
                       float fontHeight);
    void drawScrew (juce::Graphics& g, float centreX, float centreY, float angle);
    juce::Image buildWearOverlay (juce::Random& rng);

    SmallStoneAudioProcessor& processor;

    VintageKnob rateKnob;
    ColourSwitch colourSwitch;
    FootSwitch footSwitch;
    WearOverlay wearOverlay;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> colourAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    juce::Image background;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalPanel)
};

} // namespace onctom
