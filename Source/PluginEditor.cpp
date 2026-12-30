#include "PluginEditor.h"

namespace
{
    // "-14.2 becomes "minus 1.42 LUFS", which reads more naturally aloud
    juce::String spoken (float value, const juce::String& unit)
    {
        const auto sign = value < 0.0f ? juce::String ("minus ") : juce::String();
        return sign + juce::String (std::abs (value), 1) + " " + unit;
    }
}
LoudnessEditor::LoudnessEditor (LoudnessProcessor& p)
    : AudioProcessorEditor (&p),
      loudnessProcessor (p)
{
    reportButton.onClick = [this] { reportPressed(); };
    resetButton.onClick = [this] { resetPressed(); };
    addAndMakeVisible (reportButton);
    addAndMakeVisible (resetButton);

    readout.setMultiLine (true);
    readout.setReadOnly (true);
    readout.setCaretVisible (false);
    readout.setTitle ("Loudness report");
    readout.setText ("Press Report to read the current loudness.", juce::dontSendNotification);
    addAndMakeVisible (readout);

    setSize (400, 200);
}

void LoudnessEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void LoudnessEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    auto buttonRow = area.removeFromTop (40);

    reportButton.setBounds (buttonRow.removeFromLeft (buttonRow.getWidth() / 2).reduced (4));
    resetButton.setBounds (buttonRow.reduced (4));
    readout.setBounds (area.reduced (4));
}

void LoudnessEditor::reportPressed()
{
    const auto lufs = loudnessProcessor.getIntegratedLufs();
    const auto peak = loudnessProcessor.getPeakDb();

    const auto lufsText = lufs <= -100.0f ? juce::String ("not available") : spoken (lufs, "LUFS");
    const auto peakText = peak <= -100.0f ? juce::String ("no signal") : spoken (peak, "dBFS");

    announce ("Integrated loudness " + lufsText + ", peak " + peakText);
}

void LoudnessEditor::resetPressed()
{
    loudnessProcessor.resetMeasurement();
    announce ("Measurement reset");
}

void LoudnessEditor::announce (const juce::String& message)
{
    readout.setText (message, juce::dontSendNotification);
    readout.setTitle ("Loudness report: " + message);
    readout.grabKeyboardFocus();
}
