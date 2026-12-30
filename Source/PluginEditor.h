#pragma once

#include "PluginProcessor.h"

class LoudnessEditor : public juce::AudioProcessorEditor
{
public:
    explicit LoudnessEditor (LoudnessProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void reportPressed();
    void resetPressed();
    void announce (const juce::String& message);

    LoudnessProcessor& loudnessProcessor;
    juce::TextButton reportButton { "Report" };
    juce::TextButton resetButton { "Reset" };
    juce::TextEditor readout;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoudnessEditor)
};
