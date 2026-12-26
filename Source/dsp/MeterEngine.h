#pragma once
#include "Correlation.h"
#include "LevelMeter.h"
#include "Loudness.h"
#include "SpscFifo.h"
#include "TruePeak.h"
#include <atomic>

namespace tmf
{
/** Lecturas publicadas por el hilo de audio y leidas por la interfaz. */
struct MeterReadings
{
    struct Channel
    {
        std::atomic<float> peak { kFloorDb }, rms { kFloorDb }, hold { kFloorDb },
                           maxPeak { kFloorDb }, truePeak { kFloorDb };
        std::atomic<bool> clipped { false };
    };
    Channel channel[2], mono;
    std::atomic<float> momentary { Loudness::kSilence }, shortTerm { Loudness::kSilence },
                       integrated { Loudness::kSilence }, correlation { 0.0f };
};

/** Mediciones en tiempo real. No escribe en la entrada, no reserva memoria ni bloquea. */
class MeterEngine
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        channels = std::clamp (numChannels, 1, 2);
        for (auto& m : level) m.prepare (sampleRate);
        for (auto& t : truePeak) t.prepare (sampleRate);
        loudness.prepare (sampleRate, channels);
        correlation.prepare (sampleRate);
        fifo.prepare ((size_t) sampleRate);   // 1 segundo
        publish();
    }

    void requestPeakReset() noexcept     { peakReset.store (true); }
    void requestLoudnessReset() noexcept { loudnessReset.store (true); }

    template <typename Sample>
    void process (const Sample* left, const Sample* right, int numSamples,
                  float returnDbPerSec, double holdSeconds) noexcept
    {
        if (peakReset.exchange (false))
        {
            for (auto& m : level) m.reset();
            for (auto& t : truePeak) t.reset();
        }
        if (loudnessReset.exchange (false)) loudness.reset();
        if (right == nullptr) right = left;

        for (int i = 0; i < numSamples; ++i)
        {
            const double l = finite (left[i]), r = finite (right[i]);
            level[0].push (l);
            level[1].push (r);
            level[2].push (0.5 * (l + r));
            truePeak[0].push (l);
            truePeak[1].push (r);
            loudness.push (l, r);
            correlation.push (l, r);
            fifo.push ({ (float) l, (float) r });
        }
        for (auto& m : level) m.finishBlock (returnDbPerSec, holdSeconds);
        publish();
    }

    MeterReadings readings;
    SpscFifo fifo;

private:
    template <typename Sample>
    static double finite (Sample x) noexcept { return std::isfinite (x) ? (double) x : 0.0; }

    void publish() noexcept
    {
        auto copy = [] (MeterReadings::Channel& out, const LevelMeter& in)
        {
            out.peak = in.getPeakDb();
            out.rms = in.getRmsDb();
            out.hold = in.getHoldDb();
            out.maxPeak = in.getMaxDb();
            out.clipped = in.isClipped();
        };
        for (int c = 0; c < 2; ++c)
        {
            copy (readings.channel[c], level[c]);
            readings.channel[c].truePeak = truePeak[c].getMaxDb();
        }
        copy (readings.mono, level[2]);
        readings.momentary = loudness.getMomentary();
        readings.shortTerm = loudness.getShortTerm();
        readings.integrated = loudness.getIntegrated();
        readings.correlation = correlation.get();
    }

    LevelMeter level[3];
    TruePeak truePeak[2];
    Loudness loudness;
    Correlation correlation;
    std::atomic<bool> peakReset { false }, loudnessReset { false };
    int channels = 2;
};
}
