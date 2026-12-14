#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace onctom
{
class FootSwitch final : public juce::Button,
                         private juce::Timer
{
public:
    FootSwitch();

    void paintButton (juce::Graphics& g,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;

    juce::String getTooltip() override;

private:
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    void buttonStateChanged() override;
    void timerCallback() override;

    float pressAmount = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FootSwitch)
};

} // namespace onctom
