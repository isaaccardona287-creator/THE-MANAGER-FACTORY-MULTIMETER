#include "PluginProcessor.h"

MultiMeterProcessor::MultiMeterProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "TMF_STATE", tmf::params::createLayout())
{
    lvReturn = state.getRawParameterValue ("lvReturn");
    lvHold = state.getRawParameterValue ("lvHold");
    lvHoldTime = state.getRawParameterValue ("lvHoldTime");
}

void MultiMeterProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, getTotalNumInputChannels());
    setLatencySamples (0);
}

bool MultiMeterProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet()
           && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

template <typename Sample>
void MultiMeterProcessor::analyse (const juce::AudioBuffer<Sample>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() == 0) return;

    const bool hold = lvHold->load() > 0.5f;
    engine.process (buffer.getReadPointer (0),
                    buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : nullptr,
                    buffer.getNumSamples(),
                    tmf::params::returnRateValues[(int) lvReturn->load()],
                    hold ? tmf::params::holdTimeValues[(int) lvHoldTime->load()] : 0.0);
}

void MultiMeterProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)  { analyse (b); }
void MultiMeterProcessor::processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer&) { analyse (b); }

// Interfaz provisional de JUCE. La interfaz fiel a las referencias es la siguiente etapa.
juce::AudioProcessorEditor* MultiMeterProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor (*this);
}

void MultiMeterProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void MultiMeterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultiMeterProcessor(); }
