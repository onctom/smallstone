#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace onctom
{
class ColourSwitch final : public juce::Button,
                           private juce::Timer
{
public:
    ColourSwitch();

    void paintButton (juce::Graphics& g,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;

    juce::String getTooltip() override;

private:
    void buttonStateChanged() override;
    void timerCallback() override;

    float position = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ColourSwitch)
};

} // namespace onctom
