#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cmath>

namespace onctom
{

/**
    A four-stage OTA-style phaser with a rounded-triangle LFO and a switchable
    feedback ("color") path.

    The design follows the signal flow of a vintage Small Stone: input buffer ->
    four all-pass stages -> dry/wet mix, with the last stage feeding back into
    the first when Color is engaged. The stages are slightly detuned to emulate
    component tolerances, and the LFO has a soft, asymmetric shape instead of a
    perfect triangle.
*/
class SmallStonePhaser
{
public:
    static constexpr int   maxChannels     = 2;
    static constexpr int   numStages       = 4;
    static constexpr float minRateHz       = 0.05f;
    static constexpr float maxRateHz       = 8.0f;

    SmallStonePhaser() = default;

    void prepare (double newSampleRate, int maximumBlockSize);
    void reset();

    /** Sets the target values. All changes are smoothed internally. */
    void setParameters (float rateHz, bool colourEnabled, bool bypassed) noexcept;

    void process (juce::AudioBuffer<float>& buffer) noexcept;

    double getSampleRate() const noexcept { return sampleRate; }

private:
    static constexpr int controlInterval = 16;
    static constexpr float lfoPhaseOffset = 0.017f;

    struct ChannelState
    {
        std::array<float, numStages> x1 {};
        std::array<float, numStages> y1 {};
        std::array<float, numStages> aFrom {};
        std::array<float, numStages> aTo {};

        float feedbackState = 0.0f;
        float feedbackLowpass = 0.0f;
        float dcIn = 0.0f;
        float dcInPrev = 0.0f;
        float dcOut = 0.0f;
        float dcOutPrev = 0.0f;
    };

    void updateCoefficients() noexcept;
    float nextLfoSample (float phase) const noexcept;
    float cutoffForLfo (float lfo) const noexcept;

    double sampleRate = 44100.0;
    std::array<ChannelState, maxChannels> channels {};

    float lfoPhase = 0.0f;
    int controlCounter = 0;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> rateSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> colourSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassSmoothed;

    float dcCoefficient = 0.9995f;
    float feedbackLpCoefficient = 0.4f;

    JUCE_LEAK_DETECTOR (SmallStonePhaser)
};

} // namespace onctom
