<!-- pensar: 0 -->
# Encargo: `src/app/input.cpp`

Lee SOLO `src/app/input.h` y `src/app/config.h`. No busques ni abras nada más. Usa **SDL 3** (no SDL 2): las funciones devuelven `bool` (true = bien). Escribe el archivo con Write, de una sola vez.

`nes::Button` está en `src/core/nes.h`: incluye `"../core/nes.h"`. Valores: `BtnA, BtnB, BtnSelect, BtnStart, BtnUp, BtnDown, BtnLeft, BtnRight`, en el mismo orden que los ocho primeros de `PadIndex` y que los bits 0 a 7: el botón `i` es `1 << i`.

```cpp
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
```

`update()`, en este orden:

1. `turbo_ = (turbo_ + 1) & 3; const bool turboOn = turbo_ < 2;`
2. `const bool* k = SDL_GetKeyboardState(nullptr); const bool alt = k[SDL_SCANCODE_LALT] || k[SDL_SCANCODE_RALT];`
3. Función local `padButtons(SDL_Gamepad* g, const Config& c, bool turboOn)` que devuelve u8: por cada i de 0 a 7, si `SDL_GetGamepadButton(g, c.pad[i])`, el bit i. `IdxTurboA` e `IdxTurboB`: si están presionados y `turboOn`, `BtnA` / `BtnB`. Palanca izquierda: `const int dz = static_cast<int>(c.stickDeadzone * 32767);` ejes `SDL_GAMEPAD_AXIS_LEFTX` y `LEFTY`: x > dz derecha, x < -dz izquierda, y > dz abajo, y < -dz arriba.
4. Teclado: igual con `k[config_.keys[i]]` y turbos; si `alt`, ignora la tecla cuando `config_.keys[i] == SDL_SCANCODE_RETURN`.
5. `buttons_[0]` = primer mando | teclado. `buttons_[1]` = segundo mando, o 0.
6. Estado actual de acciones en un `Actions now;`. Junta con OR todos los mandos: `lb`, `rb` (`SDL_GAMEPAD_BUTTON_LEFT_SHOULDER`, `RIGHT_SHOULDER`), `lt`, `rt` (ejes `SDL_GAMEPAD_AXIS_LEFT_TRIGGER` y `RIGHT_TRIGGER` > 16000), `south`, `east`, `start`, y la cruceta más la palanca de cada mando con una función local `padDirections(g, config_)` (bits BtnUp y BtnDown).
   - `now.menu = k[ESCAPE] || (lb && rb && !lt)`; `now.saveState = k[F5] || (lt && rb)`; `now.loadState = k[F8] || (lt && lb)`; `now.pause = k[P]`; `now.reset = k[F2]`; `now.fullscreen = k[F11] || (alt && k[RETURN])`.
   - `now.up` / `now.down`: direcciones de los mandos o flechas. `now.pageUp = k[PAGEUP] || (lb && !rb)`; `now.pageDown = k[PAGEDOWN] || (rb && !lb)`; `now.accept = south || start || (k[RETURN] && !alt)`; `now.back = east || k[ESCAPE]`.
   - `fastForward_ = k[TAB] || rt;`
7. `actions_` = flancos: cada campo es `now.x && !held_.x` (escribe los doce). Repetición de arriba/abajo:
```cpp
const u64 t = SDL_GetTicks();
if (now.up || now.down) {
    if (actions_.up || actions_.down) repeatAt_ = t + 400;
    else if (t >= repeatAt_) { actions_.up = now.up; actions_.down = now.down; repeatAt_ = t + 80; }
}
held_ = now;
```

`padName(i)`: nombre con `SDL_GetGamepadName`, o `"Mando"` si es nulo o i no existe. Destructor: `SDL_CloseGamepad` de cada mando.
