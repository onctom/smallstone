#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace onctom
{
namespace
{
    juce::String formatRate (float value, int maximumStringLength)
    {
        juce::ignoreUnused (maximumStringLength);
        return juce::String (value, value < 1.0f ? 2 : 1) + " Hz";
    }

    constexpr const char* stateTypeName = "SMALLSTONE_STATE";
}

juce::NormalisableRange<float> SmallStoneAudioProcessor::getRateRange()
{
    juce::NormalisableRange<float> range (SmallStonePhaser::minRateHz,
                                          SmallStonePhaser::maxRateHz);

    // More travel at the slow, lush end of the sweep, like the original's
    // reverse-log rate pot.
    range.setSkewForCentre (0.75f);
    return range;
}

SmallStoneAudioProcessor::SmallStoneAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, juce::Identifier (stateTypeName), createParameterLayout())
{
    bypassParameter = apvts.getParameter (ParamIDs::bypass);
    jassert (bypassParameter != nullptr);
}

juce::AudioProcessorValueTreeState::ParameterLayout SmallStoneAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::rate, 1 },
        "Rate",
        getRateRange(),
        0.6f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("Hz")
            .withStringFromValueFunction (formatRate)));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::colour, 1 },
        "Color",
        false,
        juce::AudioParameterBoolAttributes()
            .withStringFromValueFunction ([] (bool value, int)
            {
                return value ? juce::String ("On") : juce::String ("Off");
            })));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::bypass, 1 },
        "Bypass",
        false,
        juce::AudioParameterBoolAttributes()
            .withStringFromValueFunction ([] (bool value, int)
            {
                return value ? juce::String ("Bypassed") : juce::String ("Active");
            })));

    return layout;
}

void SmallStoneAudioProcessor::prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock)
{
    phaser.prepare (sampleRate, maximumExpectedSamplesPerBlock);
    setLatencySamples (0);
}

void SmallStoneAudioProcessor::releaseResources()
{
    phaser.reset();
}

bool SmallStoneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    if (input != output)
        return false;

    return input == juce::AudioChannelSet::mono()
        || input == juce::AudioChannelSet::stereo();
}

void SmallStoneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;

    const auto totalInputChannels = getTotalNumInputChannels();
    const auto totalOutputChannels = getTotalNumOutputChannels();

    for (int channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    const auto rate = apvts.getRawParameterValue (ParamIDs::rate)->load();
    const auto colour = apvts.getRawParameterValue (ParamIDs::colour)->load() > 0.5f;
    const auto bypass = apvts.getRawParameterValue (ParamIDs::bypass)->load() > 0.5f;

    phaser.setParameters (rate, colour, bypass);
    phaser.process (buffer);
}

juce::AudioProcessorEditor* SmallStoneAudioProcessor::createEditor()
{
    return new SmallStoneAudioProcessorEditor (*this);
}

void SmallStoneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SmallStoneAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorParameter* SmallStoneAudioProcessor::getBypassParameter() const
{
    return bypassParameter;
}

} // namespace onctom

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new onctom::SmallStoneAudioProcessor();
}
