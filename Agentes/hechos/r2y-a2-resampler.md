<!-- pensar: 0 -->
# Encargo: corregir `src/core/resampler.cpp`

Lee solo `src/core/resampler.cpp`. La estructura está bien, pero hay tres errores de cálculo. Aplica esto con Edit y termina. No busques nada más.

1. `buildFilters`: el cuerpo del bucle interior queda así (el corte se divide entre la frecuencia intermedia, y la ventana se centra igual que el sinc):
```cpp
const double x = n - frac - (kTaps - 1) / 2.0;             // edad de la muestra respecto al centro
const double arg = kPi * x * 2.0 * kCutoff / kInterHz;
const double sinc = std::abs(arg) < 1e-9 ? 1.0 : std::sin(arg) / arg;
const double u = x / (kTaps / 2.0);                         // -1..1
const double w = std::abs(u) >= 1.0 ? 0.0 : 0.42 + 0.5 * std::cos(kPi * u) + 0.08 * std::cos(2.0 * kPi * u);
polyphase_[f * kTaps + n] = static_cast<float>(sinc * w);
sum += sinc * w;
```
2. `push`, dentro del `while`: la fase sale de dónde cae la muestra de salida entre las dos últimas de entrada. Reemplaza el cálculo de `f0` y `frac` por:
```cpp
nextPhase -= 1.0;
const double late = nextPhase / phaseStep_;                 // 0..1: cuánto antes de la última entrada cae la salida
const double pos = late * kPhaseCount;
const int f0 = pos >= kPhaseCount ? kPhaseCount - 1 : static_cast<int>(pos);
const double frac = pos - f0;
```
(quita el `nextPhase -= 1.0;` que ya había, para no restar dos veces).
3. `drain`: paso alto correcto: `const float hpR = static_cast<float>(std::exp(-2.0 * kPi * 37.0 / 48000.0));` y `const float hp = hpR * (hpPrevOut_ + s - hpPrevIn_);`. Borra `hpA`.
