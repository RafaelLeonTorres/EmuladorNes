<!-- pensar: 0 -->
# Encargo: `src/app/main.cpp`

Lee SOLO `src/app/config.h`, `src/app/input.h`, `src/app/audio.h` y `src/app/menu.h`. No busques ni abras nada más. Usa **SDL 3** (no SDL 2): las funciones devuelven `bool` (true = bien). Escribe el archivo con Write, de una sola vez.

De `../core/nes.h` usarás `Nes nes`: `load(bytes, error)`, `loaded()`, `reset()`, `runFrame()`, `setButtons(jugador, u8)`, `framebuffer()` (256×240, u32 XRGB), `saveState()`, `loadState(bytes)`, `nes.audio.setRate(double)`, `nes.audio.drain(std::vector<float>&)`, y `nes.mapper->cart.battery` / `nes.mapper->cart.prgRam` (`std::vector<u8>`). Constante `kFrameHz` (60.0988).

Todo el estado va en `struct App` (sin globales mutables). Las rutas son `std::string` UTF-8; función `toPath(const std::string&)` que construye `std::filesystem::path(std::u8string(...))` y `toUtf8(path)`. Usa `std::error_code` en filesystem: nada lanza excepciones. Incluye `<SDL3/SDL_main.h>` y define `int main(int argc, char** argv)`.

## Piezas

- `readFile(ruta, límite)` → `std::vector<u8>` (vacío si falla o pasa del límite). `writeFileSafe(ruta, bytes)`: crea la carpeta, escribe en `ruta + ".tmp"`, cierra, comprueba y renombra sobre el destino.
- `App::savePath(ext)`: `base/Partidas/<nombre de la ROM sin extensión><ext>`.
- `App::saveBattery()`: si hay juego con batería y `prgRam` cambió respecto a `lastSram`, guarda `.sav` y actualiza `lastSram`.
- `App::openRom(ruta)`: `saveBattery()`; lee (64 MB); `nes.load`; si falla, `menuMessage = error` (o "No se pudo leer el archivo"), `inMenu = true` y sale con false. Si va bien: con batería, carga el `.sav` si su tamaño es igual a `prgRam`; `lastSram = prgRam`; `romPath`; `config.lastRom = ruta`; título "Emulador NES - <nombre>"; `inMenu = paused = false`; `waitRelease = true`; `audio.setPaused(false)`.
- `App::toast(texto)`: mensaje de 2 segundos (`toastUntil = SDL_GetTicks() + 2000`).
- `App::drawGame()`: fondo negro; `SDL_UpdateTexture(texture, nullptr, nes.framebuffer(), 256 * 4)`; tamaño de salida con `SDL_GetCurrentRenderOutputSize`; rectángulo centrado lo más grande posible con proporción `(tvAspect ? 256.0 * 8 / 7 : 256.0) / 240`; `SDL_RenderTexture`. Encima, si `paused` el texto "Pausa  (P para seguir)", o el toast vigente: rectángulo negro semitransparente (`SDL_SetRenderDrawBlendMode` BLEND) y texto blanco al doble con `SDL_SetRenderScale`, abajo a la izquierda. Textos en ASCII, sin acentos.

## `main`

1. Argumentos: `--autotest N` y la primera ruta que no empiece con `--`.
2. `SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0")`; `SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)`; si falla, `SDL_ShowSimpleMessageBox` y sale con 1.
3. `base = SDL_GetBasePath()`. `config.load(base + "config.ini")`; si no existía, `config.save`.
4. `SDL_CreateWindowAndRenderer("Emulador NES", ancho, alto, SDL_WINDOW_RESIZABLE | (config.fullscreen ? SDL_WINDOW_FULLSCREEN : 0), &window, &renderer)` con ancho = 256 * escala * 8 / 7 si `tvAspect` (si no 256 * escala) y alto = 240 * escala. `SDL_SetRenderVSync(renderer, 0)`. Textura `SDL_PIXELFORMAT_XRGB8888`, `SDL_TEXTUREACCESS_STREAMING`, 256×240, `SDL_SetTextureScaleMode` con LINEAR si `smooth`, si no NEAREST.
5. `audio.open(config.audioLatencyMs)` (si falla, sigue sin sonido). `menu.scan(base + "Roms")`.
6. ROM inicial: argumento; si no, `config.lastRom` si el archivo existe; si no, `inMenu = true`.
7. Con `--autotest N`: N veces: vacía los eventos hacia `input.handleEvent`, `input.update()`, `setButtons`, `runFrame`, `drawGame`, `SDL_RenderPresent`, `drain` y descarta el audio. Imprime `frames=N pads=K rom=<nombre>` con `std::printf`, `std::fflush(stdout)` y termina (0 si hay juego cargado, 2 si no).
8. Ciclo normal, en este orden (minimiza la latencia del control):
```cpp
const double period = 1e9 / kFrameHz;
double next = static_cast<double>(SDL_GetTicksNS());
while (app.running) {
    const bool turbo = app.input.fastForward() && !app.inMenu && !app.paused;
    if (!turbo) {
        next += period;
        const double now = static_cast<double>(SDL_GetTicksNS());
        if (now - next > 3 * period) next = now;                       // muy atrasado: vuelve a empezar la cuenta
        else if (next > now) SDL_DelayPrecise(static_cast<Uint64>(next - now));
    } else next = static_cast<double>(SDL_GetTicksNS());
    app.pollEvents();       // SDL_PollEvent hasta vaciar
    app.input.update();     // el control se lee justo antes de emular
    app.handleActions();
    if (app.inMenu) { app.updateMenu(); }
    else {
        if (!app.paused) app.emulate(turbo ? 4 : 1);
        app.drawGame();
    }
    SDL_RenderPresent(app.renderer);
    app.pushAudio();
}
```
- `pollEvents`: `SDL_EVENT_QUIT` → `running = false`; `SDL_EVENT_DROP_FILE` → `openRom(e.drop.data)`; todos pasan por `input.handleEvent`. Compara `input.padCount()` antes y después: si sube, toast "Mando conectado: <nombre>" (en ASCII); si baja, "Mando desconectado".
- `handleActions`: `fullscreen` → alterna `config.fullscreen` y `SDL_SetWindowFullscreen`. Fuera del menú: `menu` → `saveBattery()`, `menu.scan`, `menu.select(romPath)`, `menuMessage` vacío, `inMenu = true`, `audio.setPaused(true)`, y `return`; `pause` → alterna `paused` y `audio.setPaused(paused)`; `reset` → `nes.reset()`, toast "Reiniciado"; `saveState` → `writeFileSafe(savePath(".estado"), nes.saveState())`, toast "Estado guardado" o "No se pudo guardar"; `loadState` → si no existe, "No hay estado guardado"; si `nes.loadState` acepta, "Estado cargado"; si no, "Ese estado no es de este juego".
- `updateMenu`: si `menuJustOpened` lo pone en false y no procesa acciones en ese cuadro (así el mismo LB+RB o Esc que lo abrió no lo cierra). Si `actions().back` o `actions().menu` y `nes.loaded()`: cierra el menú (`waitRelease = true`, `audio.setPaused(paused)`). Si no, `const std::string r = menu.update(actions)`; si no está vacío, `openRom(r)`. Dibuja con `menu.draw(renderer, input, menuMessage)`. `menuJustOpened = true` se pone cada vez que se abre.
- `emulate(n)`: `u8 b0 = input.buttons(0), b1 = input.buttons(1)`; si `waitRelease`: si `(b0 | b1) == 0` lo quita; si no, usa 0 en los dos. `nes.setButtons`, `nes.audio.setRate(audio.targetRate())`; n veces `runFrame()`; en todas menos la última, `drain` y descarta. Cada 1800 cuadros, `saveBattery()`.
- `pushAudio`: `nes.audio.drain(samples)`; `audio.push(samples, config.volume)`.
9. Al salir: `saveBattery()`, `config.save`, destruye textura, renderer y ventana. `Input` y `AudioOut` deben destruirse ANTES de `SDL_Quit()`: pon `App` en un bloque interno.
