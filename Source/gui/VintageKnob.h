#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace onctom
{
class VintageKnob final : public juce::Slider
{
public:
    VintageKnob();

    void paint (juce::Graphics& g) override;
    juce::String getTooltip() override;

private:
    float knobAngle() noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VintageKnob)
};

} // namespace onctom
