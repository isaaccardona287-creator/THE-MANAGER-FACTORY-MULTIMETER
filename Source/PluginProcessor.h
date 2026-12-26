#pragma once
#include "Parameters.h"
#include "dsp/MeterEngine.h"

class MultiMeterProcessor : public juce::AudioProcessor
{
public:
    MultiMeterProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    bool supportsDoublePrecisionProcessing() const override { return true; }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    void processBlockBypassed (juce::AudioBuffer<double>&, juce::MidiBuffer&) override {}

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "The Manager Factory Multimeter"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;
    tmf::MeterEngine engine;

private:
    template <typename Sample>
    void analyse (const juce::AudioBuffer<Sample>& buffer);   // const: el audio no se modifica

    std::atomic<float>* lvReturn = nullptr;
    std::atomic<float>* lvHold = nullptr;
    std::atomic<float>* lvHoldTime = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterProcessor)
};
