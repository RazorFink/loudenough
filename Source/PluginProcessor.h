#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "LoudnessMeter.h"

class LoudnessProcessor : public juce::AudioProcessor
{
public:
    LoudnessProcessor();
    ~LoudnessProcessor() override = default;
    void resetMeasurement();
    float getIntegratedLufs() const noexcept { return integratedLufs.load(); }
    float getPeakDb() const noexcept;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {
    };
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "LoudEnough"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

private:
    std::atomic<float> integratedLufs { -100.0f };   // -100 means "no signal yet"
    loudness::IntegratedLoudnessMeter meter;
    std::atomic<float> peakLinear { 0.0f };   // largest absolute sample since reset
    std::atomic<bool> resetRequested { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoudnessProcessor)
};
