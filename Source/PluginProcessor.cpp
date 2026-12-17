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
	integratedLufs.store (-70.0f);
	peakDb.store (-100.0f);
}

void LoudnessProcessor::prepareToPlay (double /*sampleRate*/, int /*samplesPerBlock*/)
{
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
	juce::ignoreUnused (buffer);
}

juce::AudioProcessorEditor* LoudnessProcessor::createEditor()
{
	return new LoudnessEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
	return new LoudnessProcessor();
}
