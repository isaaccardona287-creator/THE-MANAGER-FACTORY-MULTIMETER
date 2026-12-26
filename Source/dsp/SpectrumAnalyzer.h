#pragma once
#include "Fft.h"
#include "SpscFifo.h"

namespace tmf
{
enum class Detection { left, right, lrMax, mono };
enum class Ballistics { rmsSlow, rmsFast, peak };
enum class Window { hann, hamming, blackmanHarris, rectangular };

/** Analizador por bandas. Se ejecuta en el hilo de la interfaz, nunca en el de audio.
    Calibracion: un seno de amplitud 1.0 centrado en una banda marca 0 dBFS. */
class SpectrumAnalyzer
{
public:
    struct Settings
    {
        Detection detection = Detection::mono;
        Ballistics ballistics = Ballistics::peak;
        Window window = Window::hann;
        int fftSize = 8192;
        int numBands = 63;            // 63 (segunda mayor) o 31 (tercio de octava)
        float returnDbPerSec = 11.8f;
        double holdSeconds = 4.0;
        float freqSmoothing = 0.0f;   // 0..1
    };

    void prepare (double sampleRate, const Settings& s)
    {
        fs = sampleRate;
        set = s;
        // Misma resolucion en Hz a 96 y 192 kHz que a 48 kHz.
        size = set.fftSize * (fs > 100000.0 ? 4 : fs > 50000.0 ? 2 : 1);
        fft.prepare (size);
        window.resize ((size_t) size);
        windowPower = 0.0;
        for (int i = 0; i < size; ++i)
        {
            const double p = 2.0 * kPi * i / size;
            double w = 1.0;
            if (set.window == Window::hann)    w = 0.5 - 0.5 * std::cos (p);
            if (set.window == Window::hamming) w = 0.54 - 0.46 * std::cos (p);
            if (set.window == Window::blackmanHarris)
                w = 0.35875 - 0.48829 * std::cos (p) + 0.14128 * std::cos (2 * p) - 0.01168 * std::cos (3 * p);
            window[(size_t) i] = w;
            windowPower += w * w;
        }
        ringL.assign ((size_t) size, 0.0);
        ringR.assign ((size_t) size, 0.0);
        work.resize ((size_t) size);
        specA.assign ((size_t) size / 2 + 1, 0.0);
        specB = specA;

        const int perOctave = set.numBands == 63 ? 6 : 3;
        const int first = set.numBands == 63 ? -36 : -17;
        centres.clear();
        for (int i = 0; i < set.numBands; ++i)
            centres.push_back (1000.0 * std::pow (2.0, (double) (first + i) / perOctave));
        halfBand = std::pow (2.0, 0.5 / perOctave);
        smoothed.assign (centres.size(), 0.0);
        bands.assign (centres.size(), kFloorDb);
        holds.assign (centres.size(), PeakHold {});
        pos = 0;
        sinceLast = 0;
    }

    void push (SpscFifo::Frame f)
    {
        ringL[(size_t) pos] = f[0];
        ringR[(size_t) pos] = f[1];
        pos = (pos + 1) % size;
        if (++sinceLast >= size / 8) { sinceLast = 0; analyse(); }
    }

    void resetPeaks() { for (auto& h : holds) h.reset(); }

    const std::vector<float>& getBandsDb() const      { return bands; }
    const std::vector<PeakHold>& getHolds() const     { return holds; }
    const std::vector<double>& getCentres() const     { return centres; }

private:
    void spectrum (int source, std::vector<double>& out)   // 0 = L, 1 = R, 2 = mono
    {
        for (int i = 0; i < size; ++i)
        {
            const auto j = (size_t) ((pos + i) % size);
            const double v = source == 0 ? ringL[j] : source == 1 ? ringR[j] : 0.5 * (ringL[j] + ringR[j]);
            work[(size_t) i] = v * window[(size_t) i];
        }
        fft.transform (work);
        const double norm = 4.0 / (size * windowPower);
        for (size_t k = 0; k < out.size(); ++k)
            out[k] = norm * std::norm (work[k]);
    }

    double bandPower (const std::vector<double>& spec, double fc) const
    {
        const double df = fs / size;
        const double lo = fc / halfBand, hi = std::min (fc * halfBand, fs / 2);
        double sum = 0.0;
        for (int k = std::max (1, (int) (lo / df)); k < (int) spec.size(); ++k)
        {
            const double a = (k - 0.5) * df, b = (k + 0.5) * df;
            if (a >= hi) break;
            const double overlap = std::min (b, hi) - std::max (a, lo);
            if (overlap > 0) sum += spec[(size_t) k] * overlap / df;
        }
        return sum;
    }

    void analyse()
    {
        const double dt = (double) (size / 8) / fs;
        const bool both = set.detection == Detection::lrMax;
        spectrum (set.detection == Detection::right ? 1 : set.detection == Detection::mono ? 2 : 0, specA);
        if (both) spectrum (1, specB);

        std::vector<double>& now = scratch;
        now.resize (centres.size());
        for (size_t i = 0; i < centres.size(); ++i)
        {
            now[i] = bandPower (specA, centres[i]);
            if (both) now[i] = std::max (now[i], bandPower (specB, centres[i]));
        }

        const double s = 0.25 * std::clamp ((double) set.freqSmoothing, 0.0, 1.0);
        for (size_t i = 0; i < centres.size(); ++i)
        {
            const double p = (1.0 - 2.0 * s) * now[i] + s * now[i > 0 ? i - 1 : i]
                             + s * now[i + 1 < now.size() ? i + 1 : i];
            if (set.ballistics == Ballistics::peak)
            {
                bands[i] = std::max (powerToDb (p), bands[i] - (float) (set.returnDbPerSec * dt));
            }
            else
            {
                const double tau = set.ballistics == Ballistics::rmsFast ? 0.125 : 1.0;
                smoothed[i] += (1.0 - std::exp (-dt / tau)) * (p - smoothed[i]);
                bands[i] = powerToDb (smoothed[i]);
            }
            holds[i].update (bands[i], dt, set.holdSeconds, set.returnDbPerSec);
        }
    }

    Settings set;
    Fft fft;
    double fs = 48000.0, windowPower = 1.0, halfBand = 1.0;
    int size = 8192, pos = 0, sinceLast = 0;
    std::vector<double> window, ringL, ringR, specA, specB, centres, smoothed, scratch;
    std::vector<std::complex<double>> work;
    std::vector<float> bands;
    std::vector<PeakHold> holds;
};
}
