<!-- pensar: 0 -->
# Encargo: `src/app/config.cpp` y `src/app/audio.cpp`

Lee SOLO `src/app/config.h` y `src/app/audio.h`. No busques ni abras nada más. Usa **SDL 3** (no SDL 2): las funciones devuelven `bool` (true = bien). Escribe el archivo con Write, de una sola vez. Son dos archivos: dos llamadas a Write.

## `config.cpp`: Config::load y Config::save, formato INI

- Abre con `std::ifstream`/`std::ofstream` sobre `std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(path.c_str())))` (la ruta es UTF-8).
- Tabla para los diez controles, en el orden de `PadIndex`: `a, b, select, start, arriba, abajo, izquierda, derecha, turbo_a, turbo_b`.
- `load`: por línea: quita espacios y `\r`; ignora vacías y las que empiezan con `;` o `#`; `[seccion]`; `clave = valor`. Sección y clave en minúsculas; el valor conserva mayúsculas. Un valor inválido se ignora.
  - `[video]` `escala` (1-6), `pantalla_completa`, `aspecto_tv`, `suavizado` (acepta si/no/1/0). `[audio]` `volumen` (0-100, se divide entre 100), `latencia_ms` (20-200). `[juego]` `ultima_rom`.
  - `[mando]` `zona_muerta` (10-90, entre 100) y los diez controles con `SDL_GetGamepadButtonFromString(valor)` (ignora si da `SDL_GAMEPAD_BUTTON_INVALID`). `[teclado]` los diez con `SDL_GetScancodeFromName(valor)` (ignora si da `SDL_SCANCODE_UNKNOWN`).
  - Números con `std::from_chars`; luego `std::clamp`.
- `save`: escribe todas las secciones con un comentario en español por grupo. En `[mando]` explica: `; Nombres: a b x y back start leftshoulder rightshoulder dpup dpdown dpleft dpright leftstick rightstick`. Usa `SDL_GetGamepadStringForButton` y `SDL_GetScancodeName`. Devuelve si se pudo escribir.

## `audio.cpp`

```cpp
bool AudioOut::open(int latencyMs) {
    latencyMs_ = latencyMs;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "256");
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 1, kRate};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!stream_) return false;
    silence(latencyMs_);
    return SDL_ResumeAudioStreamDevice(stream_);
}
```
- `silence(ms)` es una función local que recibe el stream y mete `kRate * ms / 1000` ceros con `SDL_PutAudioStreamData` (bytes = muestras * 4): `static void silence(SDL_AudioStream* s, int ms)`. Ajusta la llamada.
- Destructor: `SDL_DestroyAudioStream(stream_)` si existe.
- `queuedMs()`: `SDL_GetAudioStreamQueued(stream_) * 1000.0 / (4.0 * kRate)`; 0 sin stream.
- `push(mono, volume)`: sin stream o en pausa: solo vacía el vector. Si `queuedMs() > 4 * latencyMs_`: vacía y sale. Si `queuedMs() < 1.0`: `silence(stream_, latencyMs_ / 2)`. Multiplica cada muestra por `volume`, envía y vacía.
- `targetRate()`: sin stream `kRate`; `const double e = std::clamp((latencyMs_ - queuedMs()) / latencyMs_, -1.0, 1.0); return kRate * (1.0 + 0.005 * e);`
- `setPaused(p)`: nada si no hay stream o ya está así. Al pausar: `SDL_PauseAudioStreamDevice`, `SDL_ClearAudioStream`. Al reanudar: `silence(stream_, latencyMs_)`, `SDL_ResumeAudioStreamDevice`.
