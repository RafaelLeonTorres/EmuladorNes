// Salida de sonido con búfer corto y corrección de ritmo.
#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>

namespace nes {

class AudioOut {
public:
    static constexpr int kRate = 48000;
    AudioOut() = default;
    ~AudioOut();
    AudioOut(const AudioOut&) = delete;
    AudioOut& operator=(const AudioOut&) = delete;

    // Abre el dispositivo con ese nombre, o el predeterminado si es "" o ya no está. Cierra el anterior.
    // Si falla, el emulador sigue sin sonido.
    bool open(int latencyMs, const std::string& device = "");
    static std::vector<std::string> devices();    // nombres de las salidas disponibles
    void push(std::vector<float>& mono, float volume);  // envía y vacía el vector
    double targetRate() const;                     // frecuencia que debe usar el Resampler en el siguiente cuadro
    double queuedMs() const;
    void setPaused(bool paused);                   // en pausa: calla y vacía la cola

private:
    SDL_AudioStream* stream_ = nullptr;
    int latencyMs_ = 40;
    bool paused_ = false;
};

} // namespace nes
