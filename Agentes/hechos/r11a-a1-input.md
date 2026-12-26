<!-- pensar: 0 -->
# Encargo: reescribe `src/app/input.cpp` (mandos, teclado y reasignación de controles)

Lee SOLO `src/app/input.h`, `src/app/input.cpp` y `src/app/config.h`. No abras nada más. Los `.h` ya están actualizados: NO los cambies. Reescribe `input.cpp` entero con Write. Sin avisos con /W4. Comentarios en español. Menos de 350 líneas.

## Se conserva de lo que hay
Conexión y desconexión de mandos, `padName`, palanca izquierda como cruceta con `stickDeadzone`, flancos de las acciones, repetición de arriba/abajo, Alt libera Enter para pantalla completa, y `accept`, `back`, `up`, `down`, `pageUp`, `pageDown` fijos como ahora.

## 1. Turbo
Al empezar `update()`:
```cpp
const int period = 60 / std::clamp(config_.turboHz, 1, 30);   // cuadros por pulsación
turbo_ = (turbo_ + 1) % period;
const bool turboOn = turbo_ < (period + 1) / 2;
```

## 2. Dos teclados
Una lambda `keyButtons(const std::array<SDL_Scancode, IdxCount>& map)` que hace lo que hoy se hace con `config_.keys` (con turbo A/B y la excepción de Alt+Enter). `kb1 = keyButtons(config_.keys)` y `kb2 = keyButtons(config_.keys2)`.

## 3. Mandos
`padButtons` como ahora. `p0` = mando 0, `p1` = mando 1; si `config_.swapPads`, `std::swap(p0, p1)`.
`buttons_[0] = p0 | kb1`, `buttons_[1] = p1 | kb2` (con static_cast<u8>).
Después, si `!config_.allowOpposite`, en cada jugador: si tiene a la vez BtnUp y BtnDown quita los dos; igual con BtnLeft y BtnRight.

## 4. padState
```cpp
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
```

## 5. Atajos configurables
```cpp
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
```
- `now.menu = hot(HotMenu) || k[SDL_SCANCODE_ESCAPE];`  (Esc siempre abre el menú)
- `saveState`, `loadState`, `pause`, `reset`, `prevSlot`, `nextSlot`, `screenshot`: con `hot(HotSave)`, `hot(HotLoad)`, `hot(HotPause)`, `hot(HotReset)`, `hot(HotPrevSlot)`, `hot(HotNextSlot)`, `hot(HotShot)`.
- `now.fullscreen = hot(HotFullscreen) || (alt && k[SDL_SCANCODE_RETURN]);`
- `fastForward_ = hot(HotFast);`

## 6. Captura (reasignar un control)
`beginCapture(kind)`: `capture_ = kind`. Si kind es `Capture::None`, termina ahí. Si no: `result_ = {}`, `resultReady_ = false`, `captureEnd_ = SDL_GetTicks() + 5000`, `padSeen_ = 0`, `keySeen_ = SDL_SCANCODE_UNKNOWN`, `padBefore_` = OR de `padState` de todos los mandos, y copia el teclado actual:
```cpp
int count = 0;
const bool* k = SDL_GetKeyboardState(&count);
keysBefore_ = {};
for (int i = 0; i < count && i < SDL_SCANCODE_COUNT; ++i) keysBefore_[static_cast<std::size_t>(i)] = k[i];
```
`captureSecondsLeft()`: segundos que faltan para `captureEnd_`, redondeando hacia arriba; 0 si ya pasó.
`takeCaptured(out)`: si `!resultReady_` devuelve false; si no, `out = result_`, `resultReady_ = false` y devuelve true.

En `update()`, calcula botones y `now` como siempre y, justo antes de generar los flancos:
```cpp
if (capture_ != Capture::None) {
    updateCapture(k);
    held_ = now;          // al terminar, lo que siga pulsado no cuenta como nuevo
    actions_ = {};
    buttons_ = {};
    fastForward_ = false;
    return;
}
```
`updateCapture(k)`, en este orden:
1. `u32 pads = 0; for (SDL_Gamepad* g : pads_) pads |= padState(g);` Luego `padBefore_ &= pads;` (lo que se soltó deja de ignorarse) y `const u32 fresh = pads & ~padBefore_;`.
2. Teclado, para i de 1 a SDL_SCANCODE_COUNT - 1: si `!k[i]`, `keysBefore_[i] = false`; si `k[i] && !keysBefore_[i]` y `keySeen_` es UNKNOWN, `keySeen_ = static_cast<SDL_Scancode>(i)`.
3. Si `capture_` es Button o Combo: `padSeen_ |= fresh`.
4. "Terminar" significa `capture_ = Capture::None; resultReady_ = true; return;`.
5. Si `keySeen_` es Escape: mientras siga pulsada, `return`; al soltarla, `result_.cancelled = true` y termina. (Vale para cualquier tipo de captura.)
6. Si `keySeen_` es Delete o Backspace: mientras siga pulsada, `return`; al soltarla, termina (result_ vacío).
7. Si `capture_ == Capture::Key` y `keySeen_` no es UNKNOWN: al soltarla, `result_.key = keySeen_` y termina; mientras, `return`.
8. Si `capture_` no es Key y `padSeen_ != 0`: en cuanto se suelte alguno de esos botones (`(pads & padSeen_) != padSeen_`) construye el resultado y termina:
   - Button: el primer botón `b < SDL_GAMEPAD_BUTTON_COUNT` con `padSeen_ & padBit(b)` va a `result_.button`. Si no hay ninguno (solo gatillos): `padSeen_ = 0`, no termines.
   - Combo: `result_.combo` = como mucho dos bits de `padSeen_`: primero kPadLT y kPadRT si están, luego botones en orden, hasta juntar dos.
   Mientras no se suelte, `return`.
9. Si `keySeen_` es UNKNOWN, `padSeen_ == 0` y `SDL_GetTicks() >= captureEnd_`: `result_.cancelled = true` y termina.
