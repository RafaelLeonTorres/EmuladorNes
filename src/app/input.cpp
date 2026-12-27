// Implementación de Input: mandos SDL, teclado y reasignación de controles.
#include "input.h"
#include <algorithm>
#include <bit>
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

// Botones y gatillos pulsados de un mando, como máscara (padBit + kPadLT/kPadRT).
u32 Input::padState(SDL_Gamepad* g) const {
    u32 m = 0;
    for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b) {
        const auto button = static_cast<SDL_GamepadButton>(b);
        if (SDL_GetGamepadButton(g, button)) m |= padBit(button);
    }
    if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000) m |= kPadLT;
    if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000) m |= kPadRT;
    return m;
}

void Input::update() {
    const int period = 60 / std::clamp(config_.turboHz, 1, 30);   // cuadros por pulsación
    turbo_ = (turbo_ + 1) % period;
    const bool turboOn = turbo_ < (period + 1) / 2;
    const bool* k = SDL_GetKeyboardState(nullptr);
    const bool alt = k[SDL_SCANCODE_LALT] || k[SDL_SCANCODE_RALT];

    // Botones del mando i (mapa config_.pad) más turbos y palanca izquierda como cruceta.
    auto padButtons = [&](SDL_Gamepad* g, bool turboOn) {
        u8 b = 0;
        for (int i = 0; i < 8; ++i)
            if (SDL_GetGamepadButton(g, config_.pad[static_cast<PadIndex>(i)])) b |= static_cast<u8>(1u << i);
        if (turboOn && SDL_GetGamepadButton(g, config_.pad[IdxTurboA])) b |= BtnA;
        if (turboOn && SDL_GetGamepadButton(g, config_.pad[IdxTurboB])) b |= BtnB;
        const int dz = static_cast<int>(config_.stickDeadzone * 32767);
        const int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX);
        const int y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
        if (x > dz) b |= BtnRight;
        if (x < -dz) b |= BtnLeft;
        if (y > dz) b |= BtnDown;
        if (y < -dz) b |= BtnUp;
        return b;
    };

    // Teclado: mismo orden que el mapa; Alt libera la tecla Enter para fullscreen.
    auto keyButtons = [&](const std::array<SDL_Scancode, IdxCount>& map) {
        u8 kb = 0;
        for (int i = 0; i < 8; ++i) {
            const SDL_Scancode sc = map[static_cast<PadIndex>(i)];
            if (alt && sc == SDL_SCANCODE_RETURN) continue;
            if (k[sc]) kb |= static_cast<u8>(1u << i);
        }
        if (turboOn && k[map[IdxTurboA]]) kb |= BtnA;
        if (turboOn && k[map[IdxTurboB]]) kb |= BtnB;
        return kb;
    };

    const u8 kb1 = keyButtons(config_.keys);
    const u8 kb2 = keyButtons(config_.keys2);

    u8 p0 = 0, p1 = 0;
    if (pads_.size() > 0) p0 = padButtons(pads_[0], turboOn);
    if (pads_.size() > 1) p1 = padButtons(pads_[1], turboOn);
    if (config_.swapPads) std::swap(p0, p1);
    buttons_[0] = static_cast<u8>(p0 | kb1);
    buttons_[1] = static_cast<u8>(p1 | kb2);

    // Direcciones de cruceta + palanca izquierda de un mando.
    auto padDirections = [&](SDL_Gamepad* g) {
        u8 d = 0;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP)) d |= BtnUp;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) d |= BtnDown;
        const int dz = static_cast<int>(config_.stickDeadzone * 32767);
        const int y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
        if (y > dz) d |= BtnDown;
        if (y < -dz) d |= BtnUp;
        return d;
    };

    // Atajo configurable: tecla en hotKeys o combinación de botones en hotPad.
    auto hot = [&](HotIndex h) {
        if (k[config_.hotKeys[h]]) return true;      // SDL_SCANCODE_UNKNOWN (0) nunca está pulsado
        const u32 combo = config_.hotPad[h];
        if (combo == 0) return false;
        for (SDL_Gamepad* g : pads_) {
            const u32 m = padState(g);
            // LT hace de modificador: con LT pulsado no salen los atajos que no lo usan.
            if ((m & combo) == combo && (!(m & kPadLT) || (combo & kPadLT))) return true;
        }
        return false;
    };

    u8 dirs = 0;
    bool south = false, east = false, start = false, lb = false, rb = false;
    for (SDL_Gamepad* g : pads_) {
        dirs |= padDirections(g);
        south |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_SOUTH);
        east |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_EAST);
        start |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_START);
        lb |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        rb |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    }

    // Sin allowOpposite no dejan pasar direcciones opuestas a la vez.
    if (!config_.allowOpposite) {
        for (u8& b : buttons_) {
            if ((b & BtnUp) && (b & BtnDown)) b = static_cast<u8>(b & ~(BtnUp | BtnDown));
            if ((b & BtnLeft) && (b & BtnRight)) b = static_cast<u8>(b & ~(BtnLeft | BtnRight));
        }
    }

    // Estado actual de las acciones del menú. Esc siempre abre el menú.
    Actions now;
    now.menu = hot(HotMenu) || k[SDL_SCANCODE_ESCAPE];
    now.saveState = hot(HotSave);
    now.loadState = hot(HotLoad);
    now.pause = hot(HotPause);
    now.reset = hot(HotReset);
    now.prevSlot = hot(HotPrevSlot);
    now.nextSlot = hot(HotNextSlot);
    now.screenshot = hot(HotShot);
    now.fullscreen = hot(HotFullscreen) || (alt && k[SDL_SCANCODE_RETURN]);
    now.up = (dirs & BtnUp) || k[SDL_SCANCODE_UP];
    now.down = (dirs & BtnDown) || k[SDL_SCANCODE_DOWN];
    now.pageUp = k[SDL_SCANCODE_PAGEUP] || (lb && !rb);
    now.pageDown = k[SDL_SCANCODE_PAGEDOWN] || (rb && !lb);
    now.accept = south || start || (k[SDL_SCANCODE_RETURN] && !alt);
    now.back = east || k[SDL_SCANCODE_ESCAPE];
    fastForward_ = hot(HotFast);
    rewinding_ = hot(HotRewind);
    slowMotion_ = hot(HotSlow);
    now.frameStep = hot(HotFrame);

    // Mientras se reasigna un control no salen acciones ni botones.
    if (capture_ != Capture::None) {
        updateCapture(k);
        held_ = now;          // al terminar, lo que siga pulsado no cuenta como nuevo
        actions_ = {};
        buttons_ = {};
        fastForward_ = rewinding_ = slowMotion_ = false;
        return;
    }

    // Flancos: solo el instante en que se presiona cada acción.
    actions_.menu = now.menu && !held_.menu;
    actions_.saveState = now.saveState && !held_.saveState;
    actions_.loadState = now.loadState && !held_.loadState;
    actions_.pause = now.pause && !held_.pause;
    actions_.reset = now.reset && !held_.reset;
    actions_.prevSlot = now.prevSlot && !held_.prevSlot;
    actions_.nextSlot = now.nextSlot && !held_.nextSlot;
    actions_.screenshot = now.screenshot && !held_.screenshot;
    actions_.frameStep = now.frameStep && !held_.frameStep;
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

void Input::beginCapture(Capture kind) {
    capture_ = kind;
    if (kind == Capture::None) return;
    result_ = {};
    resultReady_ = false;
    captureEnd_ = SDL_GetTicks() + 5000;
    padSeen_ = 0;
    keySeen_ = SDL_SCANCODE_UNKNOWN;
    padBefore_ = 0;
    for (SDL_Gamepad* g : pads_) padBefore_ |= padState(g);
    // Copia del teclado actual: lo que ya estaba pulsado no cuenta como nuevo.
    int count = 0;
    const bool* k = SDL_GetKeyboardState(&count);
    keysBefore_ = {};
    for (int i = 0; i < count && i < SDL_SCANCODE_COUNT; ++i) keysBefore_[static_cast<std::size_t>(i)] = k[i];
}

// Segundos que faltan para que caduque la captura, redondeando hacia arriba.
int Input::captureSecondsLeft() const {
    if (capture_ == Capture::None) return 0;
    const u64 t = SDL_GetTicks();
    if (t >= captureEnd_) return 0;
    return static_cast<int>((captureEnd_ - t + 999) / 1000);
}

bool Input::takeCaptured(Captured& out) {
    if (!resultReady_) return false;
    out = result_;
    resultReady_ = false;
    return true;
}

// Avance de la captura. Termina al soltar lo pulsado, con Esc (cancelar) o Supr/Retroceso (vacío).
void Input::updateCapture(const bool* keys) {
    u32 pads = 0;
    for (SDL_Gamepad* g : pads_) pads |= padState(g);
    padBefore_ &= pads;                 // lo que se soltó deja de ignorarse
    const u32 fresh = pads & ~padBefore_;

    // Al reasignar un botón del mando, del teclado solo importan las teclas de cancelar y borrar.
    for (int i = 1; i < SDL_SCANCODE_COUNT; ++i) {
        if (!keys[i]) keysBefore_[static_cast<std::size_t>(i)] = false;
        const bool wanted = capture_ == Capture::Key || i == SDL_SCANCODE_ESCAPE || i == SDL_SCANCODE_DELETE
                            || i == SDL_SCANCODE_BACKSPACE;
        if (wanted && keys[i] && !keysBefore_[static_cast<std::size_t>(i)] && keySeen_ == SDL_SCANCODE_UNKNOWN)
            keySeen_ = static_cast<SDL_Scancode>(i);
    }

    if (capture_ == Capture::Button || capture_ == Capture::Combo) padSeen_ |= fresh;

    auto finish = [&] { capture_ = Capture::None; resultReady_ = true; };

    if (keySeen_ == SDL_SCANCODE_ESCAPE) {
        if (keys[SDL_SCANCODE_ESCAPE]) return;
        result_.cancelled = true;
        finish();
        return;
    }
    if (keySeen_ == SDL_SCANCODE_DELETE || keySeen_ == SDL_SCANCODE_BACKSPACE) {
        if (keys[keySeen_]) return;
        finish();                       // result_ queda vacío
        return;
    }
    if (capture_ == Capture::Key && keySeen_ != SDL_SCANCODE_UNKNOWN) {
        if (keys[keySeen_]) return;
        result_.key = keySeen_;
        finish();
        return;
    }
    if (capture_ != Capture::Key && padSeen_ != 0) {
        if ((pads & padSeen_) == padSeen_) return;   // mientras siga pulsado, espera
        if (capture_ == Capture::Button) {
            int found = -1;
            for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b)
                if (padSeen_ & padBit(static_cast<SDL_GamepadButton>(b))) { found = b; break; }
            if (found < 0) { padSeen_ = 0; return; } // solo gatillos: no vale como botón
            result_.button = static_cast<SDL_GamepadButton>(found);
        } else {
            // Combo: como mucho dos bits; primero los gatillos, luego botones en orden.
            u32 c = 0;
            if (padSeen_ & kPadLT) c |= kPadLT;
            if (padSeen_ & kPadRT) c |= kPadRT;
            for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT && std::popcount(c) < 2; ++b) {
                const u32 bit = padBit(static_cast<SDL_GamepadButton>(b));
                if (padSeen_ & bit) c |= bit;
            }
            result_.combo = c;
        }
        finish();
        return;
    }
    if (keySeen_ == SDL_SCANCODE_UNKNOWN && padSeen_ == 0 && SDL_GetTicks() >= captureEnd_) {
        result_.cancelled = true;
        finish();
    }
}

const char* Input::padName(int i) const {
    if (i < 0 || static_cast<std::size_t>(i) >= pads_.size()) return "Mando";
    const char* n = SDL_GetGamepadName(pads_[static_cast<std::size_t>(i)]);
    return n ? n : "Mando";
}

} // namespace nes
