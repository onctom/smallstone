#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "dsp/SmallStonePhaser.h"

namespace onctom
{
namespace ParamIDs
{
    inline constexpr const char* rate   = "rate";
    inline constexpr const char* colour = "color";
    inline constexpr const char* bypass = "bypass";
}

class SmallStoneAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr const char* productName = "SmallStone";
    static constexpr const char* companyName = "oncTom";

    SmallStoneAudioProcessor();
    ~SmallStoneAudioProcessor() override = default;

    static juce::NormalisableRange<float> getRateRange();

    //==========================================================================
    void prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    using juce::AudioProcessor::processBlock;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==========================================================================
    const juce::String getName() const override { return productName; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==========================================================================
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    SmallStonePhaser phaser;
    juce::RangedAudioParameter* bypassParameter = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmallStoneAudioProcessor)
};

} // namespace onctom
