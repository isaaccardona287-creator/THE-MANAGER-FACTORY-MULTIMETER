#pragma once
#include "Common.h"
#include <array>

namespace tmf
{
/** Pico real de un canal por sobremuestreo FIR (4x hasta 96 kHz, 2x por encima). */
class TruePeak
{
public:
    void prepare (double sampleRate)
    {
        factor = sampleRate < 100000.0 ? 4 : 2;
        for (int p = 0; p < factor; ++p)
        {
            double sum = 0.0;
            for (int i = 0; i < kTaps; ++i)
            {
                const double t = i - (kTaps / 2 - 1) - (double) p / factor;
                const double sinc = std::abs (t) < 1.0e-9 ? 1.0 : std::sin (kPi * t) / (kPi * t);
                const double w = 0.5 + 0.5 * std::cos (kPi * t / (kTaps / 2));
                coeffs[(size_t) p][(size_t) i] = sinc * w;
                sum += sinc * w;
            }
            for (auto& c : coeffs[(size_t) p]) c /= sum;
        }
        reset();
    }

    void reset() { history.fill (0.0); pos = 0; maxValue = 0.0; }

    void push (double x) noexcept
    {
        history[(size_t) pos] = x;
        pos = (pos + 1) % kTaps;
        maxValue = std::max (maxValue, std::abs (x));
        for (int p = 0; p < factor; ++p)
        {
            double y = 0.0;
            for (int i = 0; i < kTaps; ++i)
                y += coeffs[(size_t) p][(size_t) i] * history[(size_t) ((pos + i) % kTaps)];
            maxValue = std::max (maxValue, std::abs (y));
        }
    }

    float getMaxDb() const { return ampToDb (maxValue); }

private:
    static constexpr int kTaps = 32;
    std::array<std::array<double, kTaps>, 4> coeffs {};
    std::array<double, kTaps> history {};
    double maxValue = 0.0;
    int pos = 0, factor = 4;
};
}
