#pragma once
#include "Common.h"

namespace tmf
{
/** Correlacion de fase L/R, de -1 a +1, integrada con 300 ms. En silencio devuelve 0. */
class Correlation
{
public:
    void prepare (double sampleRate) { coeff = 1.0 - std::exp (-1.0 / (0.3 * sampleRate)); reset(); }
    void reset() { lr = ll = rr = 0.0; }

    void push (double l, double r) noexcept
    {
        lr += coeff * (l * r - lr);
        ll += coeff * (l * l - ll);
        rr += coeff * (r * r - rr);
    }

    float get() const
    {
        const double d = std::sqrt (ll * rr);
        return d > 1.0e-10 ? (float) std::clamp (lr / d, -1.0, 1.0) : 0.0f;
    }

private:
    double coeff = 0.0, lr = 0.0, ll = 0.0, rr = 0.0;
};
}
