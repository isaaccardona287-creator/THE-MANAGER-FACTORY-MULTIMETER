#include "PluginProcessor.h"
#include <cstdio>
#include <cstring>

static int failures = 0;
static void check (const juce::String& name, bool ok)
{
    if (! ok) ++failures;
    std::printf ("%s  %s\n", ok ? "OK   " : "FALLO", name.toRawUTF8());
}

template <typename Sample>
static void passThrough (double fs, int channels, int block)
{
    MultiMeterProcessor p;
    auto set = channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add (set);
    layout.outputBuses.add (set);
    const bool accepted = p.setBusesLayout (layout);
    p.prepareToPlay (fs, block);

    juce::Random random (1);
    juce::AudioBuffer<Sample> buffer (channels, block), original;
    juce::MidiBuffer midi;
    bool identical = true;
    for (int n = 0; n < 50; ++n)
    {
        for (int c = 0; c < channels; ++c)
            for (int i = 0; i < block; ++i)
                buffer.setSample (c, i, (Sample) (random.nextDouble() * 2.4 - 1.2));
        original.makeCopyOf (buffer);
        p.processBlock (buffer, midi);
        for (int c = 0; c < channels; ++c)
            identical = identical && std::memcmp (buffer.getReadPointer (c), original.getReadPointer (c),
                                                  sizeof (Sample) * (size_t) block) == 0;
    }
    check (juce::String ("Audio identico bit a bit: ") + juce::String ((int) sizeof (Sample) * 8) + " bit, "
           + juce::String (channels) + " ch, " + juce::String (fs) + " Hz, bufer " + juce::String (block),
           accepted && identical && p.getLatencySamples() == 0);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    for (double fs : { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 })
        for (int ch : { 1, 2 })
            for (int block : { 1, 64, 1024 })
            {
                passThrough<float> (fs, ch, block);
                passThrough<double> (fs, ch, block);
            }

    juce::MemoryBlock saved;
    juce::StringArray changed;
    {
        MultiMeterProcessor p;
        for (auto* param : p.getParameters())
            param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f);
        for (auto* param : p.getParameters())
            changed.add (param->getCurrentValueAsText());
        p.getStateInformation (saved);
    }
    MultiMeterProcessor q;
    q.setStateInformation (saved.getData(), (int) saved.getSize());
    bool same = true;
    for (int i = 0; i < q.getParameters().size(); ++i)
        same = same && q.getParameters()[i]->getCurrentValueAsText() == changed[i];
    check ("Sesion: " + juce::String (changed.size()) + " parametros recuperados", same);

    std::printf ("\n%d fallos\n", failures);
    return failures == 0 ? 0 : 1;
}
