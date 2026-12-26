#include "dsp/Goniometer.h"
#include "dsp/MeterEngine.h"
#include "dsp/SpectrumAnalyzer.h"
#include <cstdio>
#include <memory>
#include <vector>

using namespace tmf;
static int failures = 0;

static void check (const char* name, double got, double want, double tol)
{
    const bool ok = std::abs (got - want) <= tol;
    if (! ok) ++failures;
    std::printf ("%s  %-48s obtenido %9.3f  esperado %9.3f (+/- %.3f)\n", ok ? "OK   " : "FALLO", name, got, want, tol);
}

static std::vector<float> sine (double fs, double f, double db, double secs, double phase = 0.0)
{
    std::vector<float> v ((size_t) (fs * secs));
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = (float) (std::pow (10.0, db / 20.0) * std::sin (2.0 * kPi * f * (double) i / fs + phase));
    return v;
}

static void run (MeterEngine& e, const std::vector<float>& l, const std::vector<float>& r, int block = 512)
{
    for (size_t i = 0; i < l.size(); i += (size_t) block)
        e.process (l.data() + i, r.data() + i, (int) std::min ((size_t) block, l.size() - i), 11.8f, 2.0);
}

int main()
{
    auto e = std::make_unique<MeterEngine>();

    for (double fs : { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 })
    {
        std::printf ("--- %.0f Hz ---\n", fs);
        e->prepare (fs, 2);
        const auto s = sine (fs, 1000.0, -23.0, 20.0);
        run (*e, s, s);
        // EBU Tech 3341, caso 1: seno estereo de 1 kHz a -23 dBFS = -23 LUFS
        check ("LUFS momentary",  e->readings.momentary,  -23.0, 0.1);
        check ("LUFS short-term", e->readings.shortTerm,  -23.0, 0.1);
        check ("LUFS integrated", e->readings.integrated, -23.0, 0.1);
        check ("Peak (dBFS)",     e->readings.channel[0].peak, -23.0, 0.1);
        check ("RMS (dBFS)",      e->readings.channel[0].rms,  -26.01, 0.1);
        check ("Correlacion en fase", e->readings.correlation, 1.0, 0.001);
    }

    const double fs = 48000.0;

    // Puerta relativa: EBU Tech 3341, caso 3 (-36 / -23 / -36 LUFS -> -23)
    e->prepare (fs, 2);
    for (auto [db, secs] : { std::pair { -36.0, 10.0 }, { -23.0, 60.0 }, { -36.0, 10.0 } })
    {
        const auto s = sine (fs, 1000.0, db, secs);
        run (*e, s, s);
    }
    check ("LUFS integrated con puerta", e->readings.integrated, -23.0, 0.1);

    // Pico real: seno a fs/4 con fase 45 grados (pico de muestra -3 dB, pico real 0 dB)
    e->prepare (fs, 2);
    const auto tp = sine (fs, fs / 4, 0.0, 1.0, kPi / 4);
    run (*e, tp, tp);
    check ("Pico de muestra", e->readings.channel[0].maxPeak, -3.01, 0.05);
    check ("Pico real",       e->readings.channel[0].truePeak, 0.0, 0.3);

    // Fase invertida y deteccion de recorte
    e->prepare (fs, 2);
    auto a = sine (fs, 500.0, -6.0, 2.0), b = a;
    for (auto& x : b) x = -x;
    run (*e, a, b);
    check ("Correlacion en contrafase", e->readings.correlation, -1.0, 0.001);
    check ("Mono de senal en contrafase", e->readings.mono.peak, kFloorDb, 0.001);
    check ("Sin recorte", e->readings.channel[0].clipped, 0, 0);
    a[100] = 1.0f;
    run (*e, a, b);
    check ("Recorte detectado", e->readings.channel[0].clipped, 1, 0);
    e->requestPeakReset();
    run (*e, b, b);
    check ("Recorte borrado con Reset", e->readings.channel[0].clipped, 0, 0);

    // Analizador: calibracion, banda correcta, detecciones y ventanas
    for (int bands : { 31, 63 })
        for (auto window : { Window::hann, Window::hamming, Window::blackmanHarris })
        {
            SpectrumAnalyzer::Settings st;
            st.numBands = bands;
            st.window = window;
            SpectrumAnalyzer an;
            an.prepare (fs, st);
            for (float x : sine (fs, 1000.0, -12.0, 1.0)) an.push ({ x, x });
            size_t top = 0;
            for (size_t i = 0; i < an.getBandsDb().size(); ++i)
                if (an.getBandsDb()[i] > an.getBandsDb()[top]) top = i;
            check ("Analyzer: banda del maximo (Hz)", an.getCentres()[top], 1000.0, 0.5);
            check ("Analyzer: nivel en 1 kHz (dBFS)", an.getBandsDb()[top], -12.0, 0.3);
        }

    for (auto [det, want, name] : { std::tuple { Detection::left, -12.0, "Detection Left" },
                                    { Detection::right, -120.0, "Detection Right (canal mudo)" },
                                    { Detection::lrMax, -12.0, "Detection L/R Max" },
                                    { Detection::mono, -18.02, "Detection Mono (-6 dB)" } })
    {
        SpectrumAnalyzer::Settings st;
        st.detection = det;
        SpectrumAnalyzer an;
        an.prepare (fs, st);
        for (float x : sine (fs, 1000.0, -12.0, 1.0)) an.push ({ x, 0.0f });
        check (name, *std::max_element (an.getBandsDb().begin(), an.getBandsDb().end()), want, 0.3);
    }

    Goniometer g;
    g.prepare (fs);
    check ("Goniometro: mono es vertical (x)", g.process ({ 0.5f, 0.5f }, 0.0f).x, 0.0, 1e-6);
    check ("Goniometro: solo L va a la izquierda", g.process ({ 0.5f, 0.0f }, 0.0f).x, -0.3536, 1e-3);
    check ("Decay: -60 dB a los 500 ms", Goniometer::persistence (0.5, 500.0), 0.001, 1e-6);

    std::printf ("\n%d fallos\n", failures);
    return failures == 0 ? 0 : 1;
}
