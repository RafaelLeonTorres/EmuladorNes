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
    bool frameStep = false;  // cuadro a cuadro
    bool up = false, down = false, pageUp = false, pageDown = false, accept = false, back = false;  // para el menú; up/down se repiten al mantener
};

// Reasignar un control: qué se espera que pulse el usuario.
enum class Capture { None, Key, Button, Combo };  // tecla, un botón del mando, o hasta dos con gatillos

// Lo capturado. cancelled: Esc o 5 s sin pulsar nada. Con Supr o Retroceso todo queda vacío.
struct Captured {
    bool cancelled = false;
    SDL_Scancode key = SDL_SCANCODE_UNKNOWN;                 // Capture::Key
    SDL_GamepadButton button = SDL_GAMEPAD_BUTTON_INVALID;   // Capture::Button
    u32 combo = 0;                                           // Capture::Combo: padBit, kPadLT y kPadRT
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
    bool rewinding() const { return rewinding_; }      // mientras se mantiene
    bool slowMotion() const { return slowMotion_; }    // mientras se mantiene
    const Actions& actions() const { return actions_; }
    int padCount() const { return static_cast<int>(pads_.size()); }
    const char* padName(int i) const;

    // Mientras hay captura no salen acciones, botones ni avance rápido. Solo cuenta lo que se
    // pulse después de empezar, y termina al soltarlo.
    void beginCapture(Capture kind);
    Capture capturing() const { return capture_; }
    int captureSecondsLeft() const;
    bool takeCaptured(Captured& out);      // true una sola vez, cuando la captura terminó

private:
    u32 padState(SDL_Gamepad* g) const;    // botones y gatillos pulsados de un mando, como máscara
    void updateCapture(const bool* keys);  // desde update() mientras capture_ != None
    Capture capture_ = Capture::None;
    Captured result_;
    bool resultReady_ = false;
    u64 captureEnd_ = 0;                   // SDL_GetTicks() en que caduca
    u32 padBefore_ = 0;                    // lo que el mando ya tenía pulsado
    u32 padSeen_ = 0;                      // botones nuevos vistos en esta captura
    std::array<bool, SDL_SCANCODE_COUNT> keysBefore_{};
    SDL_Scancode keySeen_ = SDL_SCANCODE_UNKNOWN;
    const Config& config_;
    std::vector<SDL_Gamepad*> pads_;       // en orden de conexión: el primero es el jugador 1
    std::array<u8, 2> buttons_{};
    bool fastForward_ = false, rewinding_ = false, slowMotion_ = false;
    Actions actions_, held_;               // held_: lo que estaba presionado en la actualización anterior
    int turbo_ = 0;
    u64 repeatAt_ = 0;                     // SDL_GetTicks() de la siguiente repetición de arriba/abajo
};

} // namespace nes
