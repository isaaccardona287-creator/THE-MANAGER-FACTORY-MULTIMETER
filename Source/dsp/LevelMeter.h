#pragma once
#include "Common.h"

namespace tmf
{
/** Pico (subida instantanea), RMS (constante de 300 ms), retencion y recorte de un canal.
    RMS verdadero: un seno a 0 dBFS de pico marca -3.01 dB. */
class LevelMeter
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        coeff = 1.0 - std::exp (-1.0 / (0.3 * fs));
        reset();
    }

    void reset()
    {
        meanSquare = 0.0;
        peakDb = kFloorDb;
        maxDb = kFloorDb;
        hold.reset();
        clipped = false;
        blockPeak = 0.0;
        count = 0;
    }

    void push (double x) noexcept
    {
        const double a = std::abs (x);
        blockPeak = std::max (blockPeak, a);
        meanSquare += coeff * (x * x - meanSquare);
        if (a >= 1.0) clipped = true;
        ++count;
    }

    /** Aplica la balistica al terminar cada bloque. */
    void finishBlock (float returnDbPerSec, double holdSeconds) noexcept
    {
        const double dt = count / fs;
        const float now = ampToDb (blockPeak);
        peakDb = std::max (now, peakDb - (float) (returnDbPerSec * dt));
        maxDb = std::max (maxDb, now);
        hold.update (now, dt, holdSeconds, returnDbPerSec);
        blockPeak = 0.0;
        count = 0;
    }

    float getPeakDb() const { return peakDb; }
    float getRmsDb() const  { return powerToDb (meanSquare); }
    float getHoldDb() const { return hold.value; }
    float getMaxDb() const  { return maxDb; }
    bool isClipped() const  { return clipped; }

private:
    double fs = 48000.0, coeff = 0.0, meanSquare = 0.0, blockPeak = 0.0;
    float peakDb = kFloorDb, maxDb = kFloorDb;
    int count = 0;
    bool clipped = false;
    PeakHold hold;
};
}
