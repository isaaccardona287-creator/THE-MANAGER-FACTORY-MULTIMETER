#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace tmf::params
{
inline const juce::StringArray returnRates { "3.0 dB/s", "8.7 dB/s", "11.8 dB/s", "20.0 dB/s", "30.0 dB/s" };
inline constexpr float returnRateValues[] { 3.0f, 8.7f, 11.8f, 20.0f, 30.0f };
inline const juce::StringArray holdTimes { "2 s", "4 s", "6 s", "Infinite" };
inline constexpr double holdTimeValues[] { 2.0, 4.0, 6.0, 1.0e12 };

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto choice = [&] (const char* id, const char* name, StringArray items, int def)
    { layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    auto toggle = [&] (const char* id, const char* name, bool def)
    { layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto number = [&] (const char* id, const char* name, float lo, float hi, float step, float def)
    { layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, step), def)); };

    // Valores iniciales: los visibles en la imagen de referencia del Analyzer.
    choice ("view",         "View",                   { "Analyzer", "Goniometer" }, 0);
    choice ("detection",    "Detection",              { "Left", "Right", "L/R Max", "Mono" }, 3);
    choice ("mode",         "Mode",                   { "RMS Slow", "RMS Fast", "Peak" }, 2);
    choice ("bands",        "Analyzer Bands",         { "31", "63" }, 1);
    choice ("fftSize",      "FFT Size",               { "2048", "4096", "8192", "16384" }, 2);
    choice ("window",       "Window",                 { "Hann", "Hamming", "Blackman-Harris", "Rectangular" }, 0);
    number ("freqSmooth",   "Frequency Smoothing",    0.0f, 100.0f, 1.0f, 0.0f);
    number ("top",          "Top",                    -40.0f, 20.0f, 1.0f, 5.0f);
    number ("range",        "Range",                  20.0f, 120.0f, 1.0f, 60.0f);
    choice ("anReturn",     "Analyzer Return Rate",   returnRates, 2);
    toggle ("anHold",       "Analyzer Peak Hold",     false);
    choice ("anHoldTime",   "Analyzer Peak Time",     holdTimes, 1);
    choice ("levelMode",    "Level",                  { "Peak & RMS", "Peak", "RMS" }, 0);
    choice ("lvReturn",     "Level Return Rate",      returnRates, 2);
    toggle ("lvHold",       "Level Peak Hold",        true);
    choice ("lvHoldTime",   "Level Peak Time",        holdTimes, 0);
    number ("autoGain",     "Goniometer Auto Gain",   0.0f, 100.0f, 10.0f, 50.0f);
    number ("decay",        "Goniometer Decay",       0.0f, 2000.0f, 10.0f, 500.0f);
    return layout;
}
}
