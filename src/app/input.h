// Mandos (Xbox y compatibles) y teclado.
#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "../core/common.h"
#include "config.h"

namespace nes {

// Acciones que se activaron en esta actualización (solo el momento en que se presionan).
struct Actions {
    bool menu = false, saveState = false, loadState = false, pause = false, reset = false, fullscreen = false;
    bool prevSlot = false, nextSlot = false, screenshot = false;  // F6, F7, F12
    bool up = false, down = false, pageUp = false, pageDown = false, accept = false, back = false;  // para el menú; up/down se repiten al mantener
};

class Input {
public:
    explicit Input(const Config& config) : config_(config) {}
    ~Input();
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;

    void handleEvent(const SDL_Event& e);  // mandos que se conectan o desconectan
    void update();                         // lee el estado actual. Se llama una vez por cuadro, justo antes de emular
    u8 buttons(int player) const { return buttons_[static_cast<std::size_t>(player & 1)]; }  // combinación de nes::Button
    bool fastForward() const { return fastForward_; }
    const Actions& actions() const { return actions_; }
    int padCount() const { return static_cast<int>(pads_.size()); }
    const char* padName(int i) const;

private:
    const Config& config_;
    std::vector<SDL_Gamepad*> pads_;       // en orden de conexión: el primero es el jugador 1
    std::array<u8, 2> buttons_{};
    bool fastForward_ = false;
    Actions actions_, held_;               // held_: lo que estaba presionado en la actualización anterior
    int turbo_ = 0;
    u64 repeatAt_ = 0;                     // SDL_GetTicks() de la siguiente repetición de arriba/abajo
};

} // namespace nes
