// Conversión de la salida de la APU (1 muestra por ciclo) a ~48 kHz.
#include "resampler.h"

#include <cmath>

namespace nes {

Resampler::Resampler(double outputHz) {
    buildFilters();
    setRate(outputHz);
}

void Resampler::buildFilters() {
    // Sinc con ventana de Blackman, corte en 18 kHz sobre la tasa intermedia
    // de 223721.59 Hz; cada fase normalizada para que sus coeficientes sumen 1.
    constexpr double kCutoff = 18000.0;
    // Fase 64 es la fase 0 desplazada un intervalo: así basta interpolar entre f y f+1.
    for (int f = 0; f <= kPhaseCount; f++) {
        double frac = static_cast<double>(f) / kPhaseCount;
        double sum = 0.0;
        for (int n = 0; n < kTaps; n++) {
            const double x = n - frac - (kTaps - 1) / 2.0;             // edad de la muestra respecto al centro
            const double arg = kPi * x * 2.0 * kCutoff / kInterHz;
            const double sinc = std::abs(arg) < 1e-9 ? 1.0 : std::sin(arg) / arg;
            const double u = x / (kTaps / 2.0);                         // -1..1
            const double w = std::abs(u) >= 1.0 ? 0.0 : 0.42 + 0.5 * std::cos(kPi * u) + 0.08 * std::cos(2.0 * kPi * u);
            polyphase_[f * kTaps + n] = static_cast<float>(sinc * w);
            sum += sinc * w;
        }
        if (sum != 0.0)
            for (int n = 0; n < kTaps; n++)
                polyphase_[f * kTaps + n] /= static_cast<float>(sum);
    }
}

void Resampler::setRate(double outputHz) {
    // Solo cambia el paso de fase: no borra historial ni cola.
    phaseStep_ = outputHz / kInterHz;
    if (phaseStep_ >= kPhaseCount) phaseStep_ = kPhaseCount - 1e-6;  // límite por seguridad
}

void Resampler::push(float sample) {
    groupBuf_[groupIdx_] = sample;
    groupPos_ += 1.0;
    if (groupPos_ >= kGroupSize) {
        float acc = 0.0f;
        for (int i = 0; i < 8; i++) acc += groupBuf_[i];
        ring_[writeIdx_] = acc * 0.125f;
        writeIdx_ = (writeIdx_ + 1) & 255;
        groupPos_ -= kGroupSize;
        groupIdx_ = 0;

        // Avance de fase: cada cruce por 1 emite una muestra de salida.
        // El historial se lee hacia atrás desde writeIdx_, que es justo la muestra recién escrita.
        double nextPhase = phase_ + phaseStep_;
        while (nextPhase >= 1.0) {
            nextPhase -= 1.0;
            const double late = nextPhase / phaseStep_;                 // 0..1: cuánto antes de la última entrada cae la salida
            const double pos = late * kPhaseCount;
            const int f0 = pos >= kPhaseCount ? kPhaseCount - 1 : static_cast<int>(pos);
            const double frac = pos - f0;
            const float* t0 = &polyphase_[f0 * kTaps];
            const float* t1 = &polyphase_[(f0 + 1) * kTaps];  // fase 64 == fase 0 desplazada
            double sum = 0.0;
            for (int t = 0; t < kTaps; t++) {
                float w = static_cast<float>(t0[t] + (t1[t] - t0[t]) * frac);
                sum += w * ring_[(writeIdx_ - 1 - t) & 255];
            }
            outQueue_.push_back(static_cast<float>(sum));
        }
        phase_ = nextPhase;
    } else {
        groupIdx_++;
    }
}

void Resampler::drain(std::vector<float>& out) {
    // Paso alto ~37 Hz (quita continua) y paso bajo suave ~14 kHz, ganancia 1.6, recorte a -1..1.
    const float hpR = static_cast<float>(std::exp(-2.0 * kPi * 37.0 / 48000.0));
    const float lpA = static_cast<float>(1.0 - std::exp(-2.0 * kPi * 14000.0 / 48000.0));
    for (float s : outQueue_) {
        const float hp = hpR * (hpPrevOut_ + s - hpPrevIn_);   // y[n] = a*(x[n]-x[n-1]) + y[n-1]
        hpPrevIn_ = s;
        hpPrevOut_ = hp;
        float lp = lpPrev_ + lpA * (hp - lpPrev_);       // y[n] = y[n-1] + a*(x[n]-y[n-1])
        lpPrev_ = lp;
        float v = lp * 1.6f;
        if (v > 1.0f) v = 1.0f;
        if (v < -1.0f) v = -1.0f;
        out.push_back(v);
    }
    outQueue_.clear();
}

void Resampler::clear() {
    ring_.fill(0.0f);
    groupBuf_.fill(0.0f);
    outQueue_.clear();
    groupIdx_ = 0;
    groupPos_ = 0.0;
    phase_ = 0.0;
    hpPrevIn_ = hpPrevOut_ = lpPrev_ = 0.0f;
}

} // namespace nes
