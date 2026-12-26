<!-- pensar: 0 -->
# Encargo: reescribir `src/app/main.cpp`

Lee SOLO `src/app/app.h`, `src/app/files.h`, `src/app/ui/ui.h`, `src/app/video.h` y `src/app/main.cpp` (el viejo: hay que leerlo para poder sobrescribirlo). No abras nada más. Sobrescribe `main.cpp` con Write, de una sola vez. Usa SDL 3. Sin avisos con /W4.

La lógica de la aplicación ya vive en `App` (app.cpp). `main.cpp` queda solo con arranque, eventos, dibujo del cuadro y ciclo. Menos de 180 líneas.

Incluye `app.h`, `files.h`, `ui/ui.h`, `<SDL3/SDL.h>`, `<SDL3/SDL_main.h>`, `<cstdio>`, `<cstdlib>`, `<filesystem>`, `<string>`, `<vector>`.

En `namespace nes` + namespace anónimo, copia tal cual estas dos funciones:

```cpp
void pollEvents(App& app) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        ui::processEvent(e);
        const int before = app.input.padCount();
        app.input.handleEvent(e);
        const int after = app.input.padCount();
        if (after > before) app.toast(std::string("Mando conectado: ") + app.input.padName(after - 1));
        else if (after < before) app.toast("Mando desconectado");
        if (e.type == SDL_EVENT_QUIT) app.running = false;
        else if (e.type == SDL_EVENT_DROP_FILE) app.openRom(e.drop.data);
        else if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST && app.config.pauseOnFocusLoss && app.screen == Screen::Playing)
            app.showScreen(Screen::PauseMenu);
    }
}

void drawFrame(App& app) {
    SDL_SetRenderDrawColor(app.renderer, 0, 0, 0, 255);
    SDL_RenderClear(app.renderer);
    if (app.screen == Screen::Games) app.games.draw(app.renderer, app.input, app.message);
    else if (app.nes.loaded()) app.video.draw(app.nes.framebuffer(), app.config);
    ui::begin();
    if (app.screen == Screen::PauseMenu) ui::drawPauseMenu(app);
    else if (app.screen == Screen::Settings) ui::drawSettings(app);
    if (app.paused && app.screen == Screen::Playing) ui::drawToast("Pausa  (P para seguir)");
    else if (SDL_GetTicks() < app.toastUntil) ui::drawToast(app.toastText);
    ui::end(app.renderer);
}
```

`int main(int argc, char** argv)` (fuera del namespace, con `using namespace nes;`):

1. Argumentos: `--autotest N` (cuadros), `--shot ruta.png`, `--screen games|pause|settings`, y el primer argumento que no empiece por '-' es la ROM.
2. `SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0")`; `SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)`, con SDL_ShowSimpleMessageBox y return 1 si falla.
3. Bloque `{ App app; ... }` para que App se destruya antes de `SDL_Quit`. `app.base = SDL_GetBasePath();`. Si `!app.config.load(app.base + "config.ini")`, `app.config.save(...)`.
4. Ventana: mismo tamaño que el main.cpp viejo; flags `SDL_WINDOW_RESIZABLE`, más `SDL_WINDOW_FULLSCREEN` si config.fullscreen, más `SDL_WINDOW_HIDDEN` si hay autotest. `SDL_CreateWindowAndRenderer` (mensaje y return 1 si falla). `SDL_SetRenderVSync(app.renderer, 0)`. `app.video.init(app.renderer)`. Si `!ui::init(app.window, app.renderer)`: mensaje y return 1. `app.audio.open(app.config.audioLatencyMs)` (si falla, sigue). `app.games.scan(app.base + "Roms")`.
5. ROM inicial: la del argumento; si no, config.lastRom si existe (`std::filesystem::exists(toPath(...), ec)`); si no, `app.showScreen(Screen::Games)`.
6. Si autotest > 0: repite hasta N cuadros mientras app.nes.loaded(): pollEvents; app.input.update(); setButtons(0 y 1) con app.input.buttons; app.nes.runFrame(); drawFrame; SDL_RenderPresent; vacía el audio con `app.nes.audio.drain(discarded)`. Después, si `--shot` no está vacío: según `--screen`, `app.showGames()`, `app.showScreen(Screen::PauseMenu)` o `app.openSettings()`; luego 5 veces: pollEvents; drawFrame; en la quinta, `SDL_Surface* s = SDL_RenderReadPixels(app.renderer, nullptr); if (s) { SDL_SavePNG(s, shot.c_str()); SDL_DestroySurface(s); }` (antes de presentar); SDL_RenderPresent. Al final imprime `"frames=%d pads=%d rom=%s\n"` con `app.gameName()`, exitCode = app.nes.loaded() ? 0 : 2, app.running = false.
7. Ciclo principal (igual que el viejo en el ritmo):

```cpp
const double period = 1e9 / kFrameHz;
double next = static_cast<double>(SDL_GetTicksNS());
while (app.running) {
    const bool turbo = app.input.fastForward() && app.screen == Screen::Playing && !app.paused;
    const double now = static_cast<double>(SDL_GetTicksNS());
    if (turbo) next = now;
    else {
        next += period;
        if (now - next > 3 * period) next = now;  // muy atrasado: vuelve a empezar la cuenta
        else if (next > now) SDL_DelayPrecise(static_cast<Uint64>(next - now));
    }
    pollEvents(app);
    app.input.update();  // el control se lee justo antes de emular: mínima latencia
    app.handleActions();
    if (app.screen == Screen::Playing && !app.paused) app.emulate(turbo ? 4 : 1);
    drawFrame(app);
    SDL_RenderPresent(app.renderer);
    app.pushAudio();
}
```
8. Al salir: `app.saveBattery()`; si no hay autotest, `app.config.save(...)`; `ui::shutdown()`; `app.video.destroy()`; `SDL_DestroyRenderer`; `SDL_DestroyWindow`. Fuera del bloque: `SDL_Quit()` y return exitCode.
