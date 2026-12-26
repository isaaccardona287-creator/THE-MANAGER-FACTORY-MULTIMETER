#pragma once
#include "SpscFifo.h"
#include "Common.h"

namespace tmf
{
/** Convierte L/R en puntos del goniometro (girados 45 grados). Hilo de interfaz.
    x: -izquierda / +derecha (senal S). y: senal M. Los datos son la senal real. */
class Goniometer
{
public:
    struct Point { float x, y; };

    void prepare (double sampleRate) { fs = sampleRate; reset(); }
    void reset() { envelope = 0.0; }

    /** autoGain: 0..1 (0 = apagado). Compensacion maxima: +40 dB. */
    Point process (SpscFifo::Frame f, float autoGain) noexcept
    {
        const double l = f[0], r = f[1];
        const double level = std::max (std::abs (l), std::abs (r));
        envelope = std::max (level, envelope * std::exp (-1.0 / (0.5 * fs)));
        const double gain = std::pow (1.0 / std::clamp (envelope, 0.01, 1.0), (double) autoGain);
        const double k = gain / std::sqrt (2.0);
        return { (float) ((r - l) * k), (float) ((l + r) * k) };
    }

    /** Opacidad que conserva el trazo anterior tras dt segundos (cae 60 dB en decayMs). */
    static float persistence (double dt, double decayMs)
    {
        return decayMs <= 0.0 ? 0.0f : (float) std::pow (0.001, dt * 1000.0 / decayMs);
    }

private:
    double fs = 48000.0, envelope = 0.0;
};
}
