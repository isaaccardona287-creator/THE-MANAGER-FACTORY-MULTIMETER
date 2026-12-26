#pragma once
#include "Common.h"
#include <array>

namespace tmf
{
/** Sonoridad segun ITU-R BS.1770 / EBU R128 (mono y estereo).
    Memoria fija: la puerta del valor integrado usa un histograma de 0.1 LU. */
class Loudness
{
public:
    static constexpr float kSilence = -120.0f;

    void prepare (double sampleRate, int numChannels)
    {
        channels = std::clamp (numChannels, 1, 2);
        blockLength = (int) std::lround (sampleRate * 0.1);

        // Filtro K: estante agudo + paso alto, recalculados para cada frecuencia de muestreo.
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (kPi * f0 / sampleRate);
            const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            for (auto& s : shelf)
                s = { (Vh + Vb * K / Q + K * K) / a0, 2.0 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0,
                      2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0 };
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (kPi * f0 / sampleRate);
            const double a0 = 1.0 + K / Q + K * K;
            for (auto& s : highPass)
                s = { 1.0, -2.0, 1.0, 2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0 };
        }
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c) { shelf[(size_t) c].clear(); highPass[(size_t) c].clear(); }
        ring.fill (0.0);
        histCount.fill (0);
        histEnergy.fill (0.0);
        acc = 0.0;
        inBlock = 0;
        blocks = 0;
        momentary = shortTerm = integrated = kSilence;
    }

    void push (double l, double r) noexcept
    {
        const double a = highPass[0].process (shelf[0].process (l));
        acc += a * a;
        if (channels == 2)
        {
            const double b = highPass[1].process (shelf[1].process (r));
            acc += b * b;
        }
        if (++inBlock == blockLength) finishBlock();
    }

    float getMomentary() const  { return momentary; }
    float getShortTerm() const  { return shortTerm; }
    float getIntegrated() const { return integrated; }

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        Biquad() = default;
        Biquad (double B0, double B1, double B2, double A1, double A2) : b0 (B0), b1 (B1), b2 (B2), a1 (A1), a2 (A2) {}
        double process (double x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
        void clear() { z1 = z2 = 0.0; }
    };

    static float toLufs (double energy) { return energy > 1.0e-12 ? (float) (-0.691 + 10.0 * std::log10 (energy)) : kSilence; }

    double average (int n) const noexcept
    {
        double s = 0.0;
        for (int i = 0; i < n; ++i)
            s += ring[(size_t) ((blocks - 1 - i) % 30)];
        return s / n;
    }

    void finishBlock() noexcept
    {
        ring[(size_t) (blocks % 30)] = acc / blockLength;
        ++blocks;
        acc = 0.0;
        inBlock = 0;

        if (blocks >= 30) shortTerm = toLufs (average (30));
        if (blocks < 4) return;

        const double e = average (4);
        momentary = toLufs (e);
        if (momentary < -70.0f) return;     // puerta absoluta

        const int bin = std::clamp ((int) ((momentary + 70.0f) * 10.0f), 0, kBins - 1);
        ++histCount[(size_t) bin];
        histEnergy[(size_t) bin] += e;

        double total = 0.0;
        long long n = 0;
        for (int i = 0; i < kBins; ++i) { total += histEnergy[(size_t) i]; n += histCount[(size_t) i]; }
        const float gate = toLufs (total / (double) n) - 10.0f;   // puerta relativa

        total = 0.0;
        n = 0;
        for (int i = std::max (0, (int) std::ceil ((gate + 70.0f) * 10.0f)); i < kBins; ++i)
        {
            total += histEnergy[(size_t) i];
            n += histCount[(size_t) i];
        }
        integrated = n > 0 ? toLufs (total / (double) n) : kSilence;
    }

    static constexpr int kBins = 1000;       // -70 a +30 LUFS
    std::array<Biquad, 2> shelf, highPass;
    std::array<double, 30> ring {};
    std::array<long long, kBins> histCount {};
    std::array<double, kBins> histEnergy {};
    double acc = 0.0;
    int blockLength = 4800, inBlock = 0, channels = 2;
    long long blocks = 0;
    float momentary = kSilence, shortTerm = kSilence, integrated = kSilence;
};
}
