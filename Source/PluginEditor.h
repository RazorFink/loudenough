#pragma once

#include "PluginProcessor.h"

class LoudnessEditor : public juce::AudioProcessorEditor
{
public:
	explicit LoudnessEditor (LoudnessProcessor&);

	void paint (juce::Graphics&) override;
	void resized() override;

private:
	juce::Label label;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoudnessEditor)
};
