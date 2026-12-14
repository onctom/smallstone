#include "dsp/SmallStonePhaser.h"

namespace onctom
{
namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;

    // Slight per-stage detuning gives the four notches a little more character
    // than a perfectly matched filter bank.
    constexpr float stageRatios[SmallStonePhaser::numStages] = { 0.90f, 1.0f, 1.075f, 1.16f };

    // A tiny amount of stereo decorrelation makes the effect feel wider without
    // turning it into a different (stereo) pedal.
    constexpr float channelRatios[SmallStonePhaser::maxChannels][SmallStonePhaser::numStages] =
    {
        { 0.985f, 1.0f, 1.015f, 1.035f },
        { 1.015f, 0.985f, 1.035f, 0.985f }
    };

    inline float softClip (float x) noexcept
    {
        return std::tanh (x);
    }

    inline float onePoleCoefficient (double sampleRate, float frequencyHz) noexcept
    {
        return 1.0f - std::exp (-twoPi * frequencyHz / (float) sampleRate);
    }
}

void SmallStonePhaser::prepare (double newSampleRate, int maximumBlockSize)
{
    juce::ignoreUnused (maximumBlockSize);

    sampleRate = juce::jmax (8000.0, newSampleRate);

    rateSmoothed.reset (sampleRate, 0.05);
    colourSmoothed.reset (sampleRate, 0.025);
    bypassSmoothed.reset (sampleRate, 0.02);

    rateSmoothed.setCurrentAndTargetValue (0.6f);
    colourSmoothed.setCurrentAndTargetValue (0.0f);
    bypassSmoothed.setCurrentAndTargetValue (0.0f);

    dcCoefficient = std::exp (-twoPi * 12.0f / (float) sampleRate);
    feedbackLpCoefficient = onePoleCoefficient (sampleRate, 3600.0f);

    reset();
}

void SmallStonePhaser::reset()
{
    for (auto& channel : channels)
    {
        channel = ChannelState {};
    }

    lfoPhase = 0.0f;
    controlCounter = 0;

    // The first call seeds aFrom/aTo; the second call collapses the initial
    // interpolation ramp so the first block starts at the correct cutoff.
    updateCoefficients();
    updateCoefficients();
}

void SmallStonePhaser::setParameters (float rateHz, bool colourEnabled, bool bypassed) noexcept
{
    const auto clampedRate = juce::jlimit (minRateHz, maxRateHz, rateHz);

    if (! juce::approximatelyEqual (rateSmoothed.getTargetValue(), clampedRate))
        rateSmoothed.setTargetValue (clampedRate);

    const auto colourTarget = colourEnabled ? 1.0f : 0.0f;

    if (! juce::approximatelyEqual (colourSmoothed.getTargetValue(), colourTarget))
        colourSmoothed.setTargetValue (colourTarget);

    const auto bypassTarget = bypassed ? 1.0f : 0.0f;

    if (! juce::approximatelyEqual (bypassSmoothed.getTargetValue(), bypassTarget))
        bypassSmoothed.setTargetValue (bypassTarget);
}

float SmallStonePhaser::nextLfoSample (float phase) const noexcept
{
    auto wrapped = phase - std::floor (phase);

    // Triangle wave, rounded off so the turnarounds glide rather than snap.
    const auto triangle = 4.0f * std::abs (wrapped - 0.5f) - 1.0f;
    auto value = softClip (triangle * 1.65f) / std::tanh (1.65f);

    // A touch of second-harmonic asymmetry, like a real opto/OTA LFO.
    value += 0.028f * std::sin (twoPi * (2.0f * wrapped + 0.17f));
    value += 0.012f * std::sin (twoPi * (3.0f * wrapped + 0.53f));

    return juce::jlimit (-1.0f, 1.0f, value);
}

float SmallStonePhaser::cutoffForLfo (float lfo) const noexcept
{
    constexpr float minCutoff = 135.0f;
    constexpr float maxCutoff = 2500.0f;

    const auto normalised = juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * lfo);
    const auto logRange = std::log (maxCutoff / minCutoff);

    return minCutoff * std::exp (normalised * logRange);
}

void SmallStonePhaser::updateCoefficients() noexcept
{
    for (int ch = 0; ch < maxChannels; ++ch)
    {
        auto& state = channels[(size_t) ch];

        const auto phase = lfoPhase + (float) ch * lfoPhaseOffset;
        const auto cutoff = cutoffForLfo (nextLfoSample (phase));

        for (int stage = 0; stage < numStages; ++stage)
        {
            const auto stageFrequency = juce::jlimit (20.0f,
                                                      (float) sampleRate * 0.45f,
                                                      cutoff * stageRatios[stage]
                                                               * channelRatios[ch][stage]);

            const auto tangent = std::tan (juce::MathConstants<float>::pi
                                           * stageFrequency / (float) sampleRate);

            state.aFrom[(size_t) stage] = state.aTo[(size_t) stage];
            state.aTo[(size_t) stage] = (tangent - 1.0f) / (tangent + 1.0f);
        }
    }
}

void SmallStonePhaser::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = juce::jmin (buffer.getNumChannels(), maxChannels);

    if (numSamples == 0 || numChannels == 0)
        return;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto rate = rateSmoothed.getNextValue();
        const auto colour = colourSmoothed.getNextValue();
        const auto bypass = bypassSmoothed.getNextValue();

        const auto phaseIncrement = rate / (float) sampleRate;

        if (controlCounter == 0)
            updateCoefficients();

        const auto interpolation = (float) (controlCounter + 1) / (float) controlInterval;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& state = channels[(size_t) ch];
            const auto dry = buffer.getSample (ch, sample);

            // Remove any DC before the all-pass network.
            state.dcOut = dry - state.dcInPrev + dcCoefficient * state.dcOutPrev;
            state.dcInPrev = dry;
            state.dcOutPrev = state.dcOut;

            const auto input = state.dcOut;
            const auto feedbackAmount = 0.72f * colour;

            auto stageInput = input + feedbackAmount * softClip (state.feedbackState);

            for (int stage = 0; stage < numStages; ++stage)
            {
                const auto& from = state.aFrom[(size_t) stage];
                const auto& to   = state.aTo[(size_t) stage];
                const auto coefficient = from + (to - from) * interpolation;

                const auto stageOutput = coefficient * stageInput
                                       + state.x1[(size_t) stage]
                                       - coefficient * state.y1[(size_t) stage];

                state.x1[(size_t) stage] = stageInput;
                state.y1[(size_t) stage] = stageOutput;
                stageInput = stageOutput;
            }

            const auto phased = stageInput;
            state.feedbackLowpass += feedbackLpCoefficient * (phased - state.feedbackLowpass);
            state.feedbackState = state.feedbackLowpass;

            // The original sums dry and phased signals. Keep a little headroom
            // and add a gentle output stage so the feedback path blooms nicely.
            auto wet = 0.5f * (input + phased);
            wet = softClip (wet * 1.08f) / 1.08f;

            // Crossfade to the untouched input when bypassed, so bypass is
            // bit-for-bit transparent once the smoothing has settled.
            const auto output = wet + (dry - wet) * bypass;
            buffer.setSample (ch, sample, output);
        }

        lfoPhase += phaseIncrement;

        if (lfoPhase >= 1.0f)
            lfoPhase -= std::floor (lfoPhase);

        if (++controlCounter >= controlInterval)
            controlCounter = 0;
    }
}

} // namespace onctom
