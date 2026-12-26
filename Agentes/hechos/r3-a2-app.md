<!-- pensar: 1000 -->
# Encargo: configuración, controles y sonido

Lee `src/app/config.h`, `src/app/input.h`, `src/app/audio.h` y, de `src/core/nes.h`, solo el `enum Button`. Escribe tres archivos. Usa **SDL 3** (no SDL 2): los nombres son `SDL_Gamepad`, `SDL_OpenGamepad`, `SDL_GetGamepadButton`, `SDL_GetGamepadAxis`, `SDL_EVENT_GAMEPAD_ADDED`, `SDL_EVENT_GAMEPAD_REMOVED`, `e.gdevice.which`. En SDL 3 las funciones devuelven `bool` (true = bien).

## `src/app/config.cpp`

Formato INI con secciones `[video]`, `[audio]`, `[mando]`, `[teclado]`, `[juego]`. Claves:
- video: `escala`, `pantalla_completa`, `aspecto_tv`, `suavizado` (si/no). audio: `volumen` (0-100), `latencia_ms`. juego: `ultima_rom`.
- mando: `zona_muerta` (10-90) y `a, b, select, start, arriba, abajo, izquierda, derecha, turbo_a, turbo_b`, con los nombres de `SDL_GetGamepadStringForButton` / `SDL_GetGamepadButtonFromString` (a, b, x, y, back, start, leftshoulder, dpup...). teclado: las mismas diez, con `SDL_GetScancodeName` / `SDL_GetScancodeFromName`.
- Al leer: ignora espacios, líneas vacías, `;` y `#` al inicio, y mayúsculas en claves y secciones. Usa `std::from_chars` o equivalente (sin excepciones). Limita cada número a su rango.
- Abre los archivos con `std::filesystem::path` construido desde UTF-8 (`std::u8string`), porque la carpeta puede tener acentos. `save` escribe los comentarios en español.

## `src/app/input.cpp`

- `SDL_EVENT_GAMEPAD_ADDED`: abre el mando si no está abierto (compara con `SDL_GetGamepadID`). SDL manda este evento también para los que ya estaban al arrancar. `REMOVED`: ciérralo y quítalo de la lista; los demás suben de jugador.
- `update()`:
  - Jugador 1: primer mando + teclado. Jugador 2: segundo mando.
  - Botones según `config_.pad` y `config_.keys` (`SDL_GetKeyboardState`). La palanca izquierda también es cruceta, con `stickDeadzone` por eje (-32768..32767; ojo: en Y, negativo es arriba).
  - Turbo: `turbo_` cuenta cuadros; el botón está activo en 2 de cada 4.
  - LB, RB y los gatillos no van a la NES salvo que el usuario los asigne. Gatillo presionado: eje > 16000.
  - Acciones por flanco (true solo en la actualización en que pasan de no presionadas a presionadas), con cualquier mando:
    - menu: Esc, o LB + RB juntos sin LT. saveState: F5, o LT + RB. loadState: F8, o LT + LB. pause: P. reset: F2. fullscreen: F11 o Alt + Enter.
    - Alt + Enter no debe contar como Start: si Alt está presionado, ignora la tecla Enter.
  - `fastForward_`: Tab, o RT mantenido.
  - Menú: up/down con cruceta, palanca o flechas, y se repiten al mantener (400 ms y luego cada 80 ms con `repeatAt_`). pageUp/pageDown: LB/RB o RePág/AvPág. accept: botón SOUTH, START o Enter. back: EAST o Esc.
- `padName`: `SDL_GetGamepadName`, o "Mando" si es nulo o el índice no existe. El destructor cierra los mandos.

## `src/app/audio.cpp`

- `open`: `SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "256")`; `SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr)` con `SDL_AUDIO_F32`, 1 canal, 48000. Mete `latencyMs` de silencio y `SDL_ResumeAudioStreamDevice`.
- `push`: aplica el volumen y `SDL_PutAudioStreamData`. Si la cola pasa de 4 veces la latencia (avance rápido), descarta el envío. Si la cola llegó a 0, mete primero media latencia de silencio para recuperarse sin chasquidos seguidos. Siempre vacía el vector.
- `queuedMs`: con `SDL_GetAudioStreamQueued` (bytes; 4 por muestra).
- `targetRate`: `48000 * (1 + 0.005 * limitar((latencia - cola) / latencia, -1, 1))`. Sin audio abierto: 48000.
- `setPaused`: pausa o reanuda con `SDL_PauseAudioStreamDevice` / `SDL_ResumeAudioStreamDevice` y `SDL_ClearAudioStream`; no hagas nada si ya está en ese estado.
