// Implementación de Input: mandos SDL y teclado.
#include "input.h"
#include <algorithm>
#include "../core/nes.h"

namespace nes {

Input::~Input() {
    for (SDL_Gamepad* p : pads_) SDL_CloseGamepad(p);
}

void Input::handleEvent(const SDL_Event& e) {
    if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
        for (SDL_Gamepad* p : pads_) if (SDL_GetGamepadID(p) == e.gdevice.which) return;
        if (SDL_Gamepad* p = SDL_OpenGamepad(e.gdevice.which)) pads_.push_back(p);
    } else if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
        std::erase_if(pads_, [&](SDL_Gamepad* p) {
            if (SDL_GetGamepadID(p) != e.gdevice.which) return false;
            SDL_CloseGamepad(p);
            return true;
        });
    }
}

void Input::update() {
    turbo_ = (turbo_ + 1) & 3;
    const bool turboOn = turbo_ < 2;
    const bool* k = SDL_GetKeyboardState(nullptr);
    const bool alt = k[SDL_SCANCODE_LALT] || k[SDL_SCANCODE_RALT];

    // Botones del mando i (mapa config_.pad) más turbos y palanca izquierda.
    auto padButtons = [&](SDL_Gamepad* g, const Config& c, bool turboOn) {
        u8 b = 0;
        for (int i = 0; i < 8; ++i)
            if (SDL_GetGamepadButton(g, c.pad[static_cast<PadIndex>(i)])) b |= static_cast<u8>(1u << i);
        if (turboOn && SDL_GetGamepadButton(g, c.pad[IdxTurboA])) b |= BtnA;
        if (turboOn && SDL_GetGamepadButton(g, c.pad[IdxTurboB])) b |= BtnB;
        const int dz = static_cast<int>(c.stickDeadzone * 32767);
        const int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX);
        const int y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
        if (x > dz) b |= BtnRight;
        if (x < -dz) b |= BtnLeft;
        if (y > dz) b |= BtnDown;
        if (y < -dz) b |= BtnUp;
        return b;
    };

    // Teclado: mismo orden que config_.keys; Alt libera la tecla Enter para fullscreen.
    u8 kb = 0;
    for (int i = 0; i < 8; ++i) {
        const SDL_Scancode sc = config_.keys[static_cast<PadIndex>(i)];
        if (alt && sc == SDL_SCANCODE_RETURN) continue;
        if (k[sc]) kb |= static_cast<u8>(1u << i);
    }
    if (turboOn && k[config_.keys[IdxTurboA]]) kb |= BtnA;
    if (turboOn && k[config_.keys[IdxTurboB]]) kb |= BtnB;

    u8 p0 = 0, p1 = 0;
    if (pads_.size() > 0) p0 = padButtons(pads_[0], config_, turboOn);
    if (pads_.size() > 1) p1 = padButtons(pads_[1], config_, turboOn);
    buttons_[0] = static_cast<u8>(p0 | kb);
    buttons_[1] = p1;

    // Direcciones de cruceta + palanca izquierda de un mando.
    auto padDirections = [&](SDL_Gamepad* g, const Config& c) {
        u8 d = 0;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP)) d |= BtnUp;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) d |= BtnDown;
        const int dz = static_cast<int>(c.stickDeadzone * 32767);
        const int y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
        if (y > dz) d |= BtnDown;
        if (y < -dz) d |= BtnUp;
        return d;
    };

    // Estado actual de las acciones del menú.
    Actions now;
    bool lb = false, rb = false, lt = false, rt = false, south = false, east = false, start = false;
    u8 dirs = 0;
    for (SDL_Gamepad* g : pads_) {
        lb |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        rb |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
        lt |= SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000;
        rt |= SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000;
        south |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_SOUTH);
        east |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_EAST);
        start |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_START);
    }
    for (SDL_Gamepad* g : pads_) dirs |= padDirections(g, config_);

    now.menu = k[SDL_SCANCODE_ESCAPE] || (lb && rb && !lt);
    now.saveState = k[SDL_SCANCODE_F5] || (lt && rb);
    now.loadState = k[SDL_SCANCODE_F8] || (lt && lb);
    now.pause = k[SDL_SCANCODE_P];
    now.reset = k[SDL_SCANCODE_F2];
    now.prevSlot = k[SDL_SCANCODE_F6];
    now.nextSlot = k[SDL_SCANCODE_F7];
    now.screenshot = k[SDL_SCANCODE_F12];
    now.fullscreen = k[SDL_SCANCODE_F11] || (alt && k[SDL_SCANCODE_RETURN]);
    now.up = (dirs & BtnUp) || k[SDL_SCANCODE_UP];
    now.down = (dirs & BtnDown) || k[SDL_SCANCODE_DOWN];
    now.pageUp = k[SDL_SCANCODE_PAGEUP] || (lb && !rb);
    now.pageDown = k[SDL_SCANCODE_PAGEDOWN] || (rb && !lb);
    now.accept = south || start || (k[SDL_SCANCODE_RETURN] && !alt);
    now.back = east || k[SDL_SCANCODE_ESCAPE];
    fastForward_ = k[SDL_SCANCODE_TAB] || rt;

    // Flancos: solo el instante en que se presiona cada acción.
    actions_.menu = now.menu && !held_.menu;
    actions_.saveState = now.saveState && !held_.saveState;
    actions_.loadState = now.loadState && !held_.loadState;
    actions_.pause = now.pause && !held_.pause;
    actions_.reset = now.reset && !held_.reset;
    actions_.prevSlot = now.prevSlot && !held_.prevSlot;
    actions_.nextSlot = now.nextSlot && !held_.nextSlot;
    actions_.screenshot = now.screenshot && !held_.screenshot;
    actions_.fullscreen = now.fullscreen && !held_.fullscreen;
    actions_.up = now.up && !held_.up;
    actions_.down = now.down && !held_.down;
    actions_.pageUp = now.pageUp && !held_.pageUp;
    actions_.pageDown = now.pageDown && !held_.pageDown;
    actions_.accept = now.accept && !held_.accept;
    actions_.back = now.back && !held_.back;

    // Repetición de arriba/abajo al mantener la tecla.
    const u64 t = SDL_GetTicks();
    if (now.up || now.down) {
        if (actions_.up || actions_.down) repeatAt_ = t + 400;
        else if (t >= repeatAt_) { actions_.up = now.up; actions_.down = now.down; repeatAt_ = t + 80; }
    }
    held_ = now;
}

const char* Input::padName(int i) const {
    if (i < 0 || static_cast<std::size_t>(i) >= pads_.size()) return "Mando";
    const char* n = SDL_GetGamepadName(pads_[static_cast<std::size_t>(i)]);
    return n ? n : "Mando";
}

} // namespace nes
