# THE MANAGER FACTORY MULTIMETER: arquitectura y plan técnico

## 1. Arquitectura

```
Hilo de audio                                   Hilo de interfaz
AudioProcessor (solo lee el búfer)              AudioProcessorEditor (30-60 fps)
 └ MeterEngine                                   ├ lee MeterReadings (atómicos)
    ├ Peak / RMS / clip ── MeterReadings ──────► ├ medidores, LUFS, correlación
    ├ True Peak                                  │
    ├ Loudness (BS.1770)                         │
    ├ Correlation                                │
    └ SpscFifo (sin bloqueos) ─────────────────► ├ SpectrumAnalyzer + FFT
                                                 └ Goniometer
```

- El audio nunca se escribe. Latencia declarada: 0.
- En `processBlock` no se reserva memoria ni hay bloqueos. Si la interfaz se atrasa, la FIFO descarta muestras de visualización; los medidores no pierden ninguna.
- FFT y goniómetro corren en el hilo de interfaz para no cargar el de audio.
- Parámetros en `AudioProcessorValueTreeState`: automatizables y guardados con la sesión.

| Módulo | Archivo |
|---|---|
| AudioProcessor | `Source/PluginProcessor.*` |
| Parameter Manager | `Source/Parameters.h` |
| FFT Engine / Analyzer Engine | `Source/dsp/Fft.h`, `SpectrumAnalyzer.h` |
| Goniometer / Loudness / Correlation | `Source/dsp/Goniometer.h`, `Loudness.h`, `Correlation.h` |
| Peak y RMS / True Peak | `Source/dsp/LevelMeter.h`, `TruePeak.h` |
| Preset Manager y AudioProcessorEditor | etapas 3 y 4 |

## 2. Etapas

| Etapa | Contenido | Estado |
|---|---|---|
| 1 | Arquitectura, motor de audio, parámetros, sesión | Hecho, probado en Linux |
| 2 | Motores de medición | Hecho, probado con señales de prueba |
| 3 | Interfaz fiel a las imágenes, escalado | Pendiente |
| 4 | Presets de fábrica y de usuario (XML) | Pendiente |
| 5 | VST3 Windows, pruebas en DAW, instalador (Inno Setup) | Pendiente |
| 6 | AAX y firma | Pendiente, requiere cuentas de Avid y PACE |
| 7 | Manuales | Pendiente |

## 3. Decisiones que tomé (puedes cambiarlas)

- RMS Fast = 125 ms, RMS Slow = 1 s. Apple no publica sus constantes en las páginas consultadas.
- Return Rate: 3.0, 8.7, 11.8, 20 y 30 dB/s. Solo 11.8 sale de tu imagen.
- RMS verdadero: un seno a 0 dBFS marca -3.01 dB.
- Analyzer: un seno a 0 dBFS marca 0 dB en su banda.
- Valores iniciales: los visibles en tu imagen. Goniómetro: Auto Gain 50 %, Decay 500 ms.
- Presets: la documentación de Apple consultada no publica presets de fábrica, así que todos serán propios.

## 4. Puntos donde la imagen y el texto no coinciden

Propuesta para no mover ningún control:

- FFT, ventana, suavizado y presets: menú con clic derecho sobre el encabezado.
- LUFS Momentary: clic sobre `LU-S` alterna con `LU-M`.
- True Peak: opción del mismo menú que cambia la lectura `Peak`.

Falta la imagen de la vista Goniometer: solo llegó la del Analyzer.

## 5. Herramientas, licencias y cuentas

| Necesidad | Para qué |
|---|---|
| Visual Studio 2022 (C++), CMake 3.22+, Git | Compilar en Windows |
| JUCE 9.0.7 (se descarga solo) | AGPLv3 (publicando tu código) o licencia comercial de JUCE |
| SDK VST3 (incluido en JUCE) | Licencia MIT |
| Acuerdo AAX con Avid | El SDK viene en JUCE bajo GPLv3 o licencia de Avid; para código cerrado, la de Avid |
| Pro Tools Developer | Probar el AAX sin firmar |
| Herramientas de firma PACE e iLok | AAX que cargue en Pro Tools comercial |
| Certificado de firma de código (recomendado) | Evitar avisos de Windows en el instalador |
| Inno Setup 6 | Instalador |

## 6. Compilar

En Windows, desde la carpeta del proyecto:

```
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
```

También se puede subir el proyecto a GitHub: `.github/workflows/windows.yml` compila el VST3 en una máquina Windows. **Ese flujo y la compilación en Windows aún no se han ejecutado.**

Solo las pruebas DSP, sin JUCE: `cmake -S . -B build -DTMF_BUILD_PLUGIN=OFF`.

## 7. Verificado hasta ahora (Linux, 25-12-2026)

- `dsp_tests`: LUFS, Peak, RMS y correlación de 44.1 a 192 kHz; puerta de sonoridad; True Peak; calibración y detecciones del Analyzer; geometría del goniómetro.
- `processor_tests`: audio idéntico bit a bit en 32 y 64 bits, mono y estéreo; recuperación de 18 parámetros.
- pluginval 1.0.4, nivel 8, sin pruebas de interfaz: superado (VST3 de Linux).

Sin verificar: Windows, cualquier DAW, AAX, conjunto oficial completo de archivos EBU.
