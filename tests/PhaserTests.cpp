#include <juce_audio_basics/juce_audio_basics.h>

#include "dsp/SmallStonePhaser.h"

#include <array>
#include <cmath>
#include <iostream>

namespace
{
struct TestContext
{
    int failures = 0;

    void expect (bool condition, const juce::String& message)
    {
        if (! condition)
        {
            ++failures;
            std::cerr << "FAIL: " << message << std::endl;
        }
    }
};

void fillWithSine (juce::AudioBuffer<float>& buffer, double sampleRate, float frequency, float gain)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            const auto t = (double) sample / sampleRate;
            const auto secondHarmonic = 0.17f * std::sin (2.0f * juce::MathConstants<float>::pi
                                                         * frequency * 2.0f * (float) t);
            buffer.setSample (channel, sample,
                              gain * (std::sin (2.0f * juce::MathConstants<float>::pi
                                                * frequency * (float) t) + secondHarmonic));
        }
    }
}

void processInBlocks (onctom::SmallStonePhaser& phaser,
                      juce::AudioBuffer<float>& buffer,
                      int blockSize)
{
    for (int offset = 0; offset < buffer.getNumSamples(); offset += blockSize)
    {
        const auto numSamples = juce::jmin (blockSize, buffer.getNumSamples() - offset);
        juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(),
                                       buffer.getNumChannels(),
                                       offset,
                                       numSamples);
        phaser.process (view);
    }
}

void testBypassIsTransparent (TestContext& ctx)
{
    constexpr double sampleRate = 48000.0;
    constexpr int numSamples = (int) sampleRate;

    onctom::SmallStonePhaser phaser;
    phaser.prepare (sampleRate, 512);
    phaser.setParameters (0.7f, true, true);

    juce::AudioBuffer<float> buffer (2, numSamples);
    fillWithSine (buffer, sampleRate, 523.25f, 0.35f);
    const auto dry = buffer;

    processInBlocks (phaser, buffer, 256);

    float maxDifference = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = numSamples - 4096; sample < numSamples; ++sample)
            maxDifference = juce::jmax (maxDifference,
                                        std::abs (buffer.getSample (channel, sample)
                                                  - dry.getSample (channel, sample)));

    ctx.expect (maxDifference < 1.0e-6f,
                "Bypassed output should be transparent, max difference = "
                    + juce::String (maxDifference));
}

void testColourChangesTheSound (TestContext& ctx)
{
    constexpr double sampleRate = 48000.0;
    constexpr int numSamples = (int) (sampleRate * 2.0);

    juce::AudioBuffer<float> dryBuffer (2, numSamples);
    fillWithSine (dryBuffer, sampleRate, 330.0f, 0.28f);

    juce::AudioBuffer<float> off = dryBuffer;
    juce::AudioBuffer<float> on = dryBuffer;

    onctom::SmallStonePhaser phaserOff;
    phaserOff.prepare (sampleRate, 512);
    phaserOff.setParameters (1.7f, false, false);
    processInBlocks (phaserOff, off, 512);

    onctom::SmallStonePhaser phaserOn;
    phaserOn.prepare (sampleRate, 512);
    phaserOn.setParameters (1.7f, true, false);
    processInBlocks (phaserOn, on, 512);

    double differenceEnergy = 0.0;
    double signalEnergy = 0.0;
    const auto start = numSamples - (int) sampleRate;

    for (int channel = 0; channel < 2; ++channel)
    {
        for (int sample = start; sample < numSamples; ++sample)
        {
            const auto difference = on.getSample (channel, sample)
                                  - off.getSample (channel, sample);
            differenceEnergy += (double) difference * (double) difference;
            signalEnergy += (double) off.getSample (channel, sample)
                          * (double) off.getSample (channel, sample);
        }
    }

    const auto relativeDifference = std::sqrt (differenceEnergy
                                               / juce::jmax (1.0e-12, signalEnergy));

    ctx.expect (relativeDifference > 0.01,
                "Colour switch should audibly alter the signal, relative difference = "
                    + juce::String (relativeDifference));
}

void testDcIsBlocked (TestContext& ctx)
{
    constexpr double sampleRate = 48000.0;
    constexpr int numSamples = (int) sampleRate;

    onctom::SmallStonePhaser phaser;
    phaser.prepare (sampleRate, 512);
    phaser.setParameters (0.6f, false, false);

    juce::AudioBuffer<float> buffer (2, numSamples);
    buffer.clear();

    for (int channel = 0; channel < 2; ++channel)
        for (int sample = 0; sample < numSamples; ++sample)
            buffer.setSample (channel, sample, 0.5f);

    processInBlocks (phaser, buffer, 512);

    double mean = 0.0;

    for (int channel = 0; channel < 2; ++channel)
        for (int sample = numSamples - 2000; sample < numSamples; ++sample)
            mean += buffer.getSample (channel, sample);

    mean /= 4000.0;

    ctx.expect (std::abs (mean) < 1.0e-3,
                "DC should be blocked, residual mean = " + juce::String (mean));
}

void testStabilityAcrossSampleRates (TestContext& ctx)
{
    const std::array<double, 5> sampleRates { 8000.0, 44100.0, 48000.0, 96000.0, 192000.0 };
    const std::array<float, 3> rates { 0.05f, 0.6f, 8.0f };

    juce::Random random (0x5eed);

    for (const auto sampleRate : sampleRates)
    {
        for (const auto rate : rates)
        {
            for (const bool colour : { false, true })
            {
                onctom::SmallStonePhaser phaser;
                phaser.prepare (sampleRate, 512);
                phaser.setParameters (rate, colour, false);

                const auto numSamples = (int) (sampleRate * 1.2);
                juce::AudioBuffer<float> buffer (2, numSamples);

                for (int channel = 0; channel < 2; ++channel)
                    for (int sample = 0; sample < numSamples; ++sample)
                        buffer.setSample (channel, sample,
                                          0.8f * std::sin (2.0f * juce::MathConstants<float>::pi
                                                           * 997.0f * (float) sample
                                                           / (float) sampleRate)
                                          + 0.05f * (random.nextFloat() * 2.0f - 1.0f));

                processInBlocks (phaser, buffer, 512);

                bool allFinite = true;
                float peak = 0.0f;

                for (int channel = 0; channel < 2; ++channel)
                {
                    for (int sample = 0; sample < numSamples; ++sample)
                    {
                        const auto value = buffer.getSample (channel, sample);
                        allFinite = allFinite && std::isfinite (value);
                        peak = juce::jmax (peak, std::abs (value));
                    }
                }

                ctx.expect (allFinite,
                            "Output must remain finite at " + juce::String (sampleRate)
                                + " Hz, rate " + juce::String (rate));
                ctx.expect (peak < 4.0f,
                            "Output peak should stay bounded at " + juce::String (sampleRate)
                                + " Hz, rate " + juce::String (rate)
                                + ", peak " + juce::String (peak));
            }
        }
    }
}

void testMonoAndStereo (TestContext& ctx)
{
    constexpr double sampleRate = 44100.0;
    constexpr int numSamples = 8192;

    for (const int numChannels : { 1, 2 })
    {
        onctom::SmallStonePhaser phaser;
        phaser.prepare (sampleRate, 256);
        phaser.setParameters (3.0f, true, false);

        juce::AudioBuffer<float> buffer (numChannels, numSamples);
        fillWithSine (buffer, sampleRate, 220.0f, 0.3f);
        processInBlocks (phaser, buffer, 256);

        bool allFinite = true;

        for (int channel = 0; channel < numChannels; ++channel)
            for (int sample = 0; sample < numSamples; ++sample)
                allFinite = allFinite && std::isfinite (buffer.getSample (channel, sample));

        ctx.expect (allFinite,
                    "Output must remain finite with " + juce::String (numChannels)
                        + " channel(s)");
    }
}
}

int main()
{
    TestContext ctx;

    testBypassIsTransparent (ctx);
    testColourChangesTheSound (ctx);
    testDcIsBlocked (ctx);
    testStabilityAcrossSampleRates (ctx);
    testMonoAndStereo (ctx);

    if (ctx.failures == 0)
    {
        std::cout << "All SmallStone DSP tests passed." << std::endl;
        return 0;
    }

    std::cerr << ctx.failures << " test(s) failed." << std::endl;
    return 1;
}
