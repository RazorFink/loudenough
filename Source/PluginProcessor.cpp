#include "PluginProcessor.h"
#include "PluginEditor.h"

LoudnessProcessor::LoudnessProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void LoudnessProcessor::resetMeasurement()
{
    resetRequested.store (true);
    peakLinear.store (0.0f);
    integratedLufs.store (-100.0f);
}

float LoudnessProcessor::getPeakDb() const noexcept
{
    return juce::Decibels::gainToDecibels (peakLinear.load(), -100.0f);
}

void LoudnessProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    meter.prepare (sampleRate, getTotalNumInputChannels());
    peakLinear.store (0.0f);
    integratedLufs.store (-100.0f);
}

bool LoudnessProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return out == layouts.getMainInputChannelSet();
}

void LoudnessProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (resetRequested.exchange (false))
    {
        peakLinear.store (0.0f);
        meter.reset();
        integratedLufs.store (-100.0f);
    }

    // Peak
    float blockPeak = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        blockPeak = juce::jmax (blockPeak, buffer.getMagnitude (channel, 0, buffer.getNumSamples()));

    if (blockPeak > peakLinear.load())
        peakLinear.store (blockPeak);

    // Integrated loudness
    meter.process (buffer.getArrayOfReadPointers(), buffer.getNumChannels(), buffer.getNumSamples());
    integratedLufs.store ((float) meter.getIntegratedLufs());
}

juce::AudioProcessorEditor* LoudnessProcessor::createEditor()
{
    return new LoudnessEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LoudnessProcessor();
}
