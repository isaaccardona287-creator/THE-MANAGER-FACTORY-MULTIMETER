#pragma once
#include "Common.h"
#include <complex>
#include <vector>

namespace tmf
{
/** FFT radix-2 iterativa, con tablas precalculadas. */
class Fft
{
public:
    void prepare (int size)   // potencia de 2
    {
        n = size;
        rev.assign ((size_t) n, 0);
        int bits = 0;
        while ((1 << bits) < n) ++bits;
        for (int i = 0; i < n; ++i)
            for (int b = 0; b < bits; ++b)
                if (i & (1 << b)) rev[(size_t) i] |= 1 << (bits - 1 - b);
        tw.resize ((size_t) n / 2);
        for (int i = 0; i < n / 2; ++i)
            tw[(size_t) i] = std::polar (1.0, -2.0 * kPi * i / n);
    }

    void transform (std::vector<std::complex<double>>& x) const
    {
        for (int i = 0; i < n; ++i)
            if (i < rev[(size_t) i]) std::swap (x[(size_t) i], x[(size_t) rev[(size_t) i]]);
        for (int len = 2; len <= n; len *= 2)
            for (int i = 0; i < n; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    const auto u = x[(size_t) (i + k)];
                    const auto v = x[(size_t) (i + k + len / 2)] * tw[(size_t) (k * (n / len))];
                    x[(size_t) (i + k)] = u + v;
                    x[(size_t) (i + k + len / 2)] = u - v;
                }
    }

private:
    int n = 0;
    std::vector<int> rev;
    std::vector<std::complex<double>> tw;
};
}
