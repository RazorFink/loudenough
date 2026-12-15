#include "PluginEditor.h"

LoudnessEditor::LoudnessEditor (LoudnessProcessor& p)
	: AudioProcessorEditor (&p)
{
	label.setText ("LoudEnough (skeleton)", juce::dontSendNotification);
	label.setJustificationType (juce::Justification::centred);
	addAndMakeVisible (label);

	setSize (400, 200);
}

void LoudnessEditor::paint (juce::Graphics& g)
{
	g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void LoudnessEditor::resized()
{
	label.setBounds (getLocalBounds());
}
