#pragma once
#include <algorithm>
#include <cmath>
#include <limits>

namespace tmf
{
constexpr double kPi = 3.14159265358979323846;
constexpr float kFloorDb = -120.0f;

inline float ampToDb (double a)   { return a > 1.0e-6  ? (float) (20.0 * std::log10 (a)) : kFloorDb; }
inline float powerToDb (double p) { return p > 1.0e-12 ? (float) (10.0 * std::log10 (p)) : kFloorDb; }

/** Retencion de pico. holdSeconds = infinito para retencion permanente. */
struct PeakHold
{
    float value = kFloorDb;
    double age = 0.0;

    void reset() { value = kFloorDb; age = 0.0; }

    void update (float db, double dt, double holdSeconds, float returnDbPerSec)
    {
        if (db >= value) { value = db; age = 0.0; return; }
        age += dt;
        if (age > holdSeconds)
            value = std::max (db, value - (float) (returnDbPerSec * dt));
    }
};
}
