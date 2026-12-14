#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "gui/PedalPanel.h"

namespace onctom
{
class SmallStoneAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SmallStoneAudioProcessorEditor (SmallStoneAudioProcessor&);
    ~SmallStoneAudioProcessorEditor() override = default;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    PedalPanel panel;
    juce::TooltipWindow tooltipWindow { this, 650 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmallStoneAudioProcessorEditor)
};

} // namespace onctom
