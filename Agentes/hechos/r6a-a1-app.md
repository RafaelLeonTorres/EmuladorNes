<!-- pensar: 0 -->
# Encargo: `src/app/files.cpp` y `src/app/app.cpp`

Lee SOLO `src/app/files.h`, `src/app/app.h`, `src/app/ui/ui.h` y `src/app/main.cpp`. No abras nada más. Escribe cada archivo con Write, de una sola vez (primero files.cpp). Usa SDL 3 (no SDL 2). Sin avisos con /W4.

Es una reorganización: hoy `main.cpp` lo hace todo; mueves la lógica a estos dos archivos. NO modifiques `main.cpp`.

## files.cpp
Copia tal cual desde `main.cpp` las funciones `toPath`, `toUtf8`, `stemOf`, `readFile` y `writeFileSafe`, dentro de `namespace nes` (no en un namespace anónimo). Incluye `files.h`, `<fstream>`, `<system_error>`.

## app.cpp
Incluye `app.h`, `files.h`, `ui/ui.h`, `<filesystem>`. Todo en `namespace nes`. En un namespace anónimo: `constexpr std::size_t kRomMax = 64u * 1024u * 1024u;`

- `toast(text)`: toastText = text; toastUntil = SDL_GetTicks() + 2000.
- `gameName()`: stemOf(romPath).  `savePath(ext)`: base + "Partidas/" + gameName() + ext.
- `openRom(path)`: saveBattery(); data = readFile(path, kRomMax); std::string error. Si data está vacío o !nes.load(data, error): message = error.empty() ? "No se pudo leer el archivo" : error; showScreen(Screen::Games); return false. Si carga: si nes.mapper->cart.battery, lee savePath(".sav") (hay que asignar romPath antes) con límite nes.mapper->cart.prgRam.size() y, si mide exactamente eso, cópialo a nes.mapper->cart.prgRam. Después: lastSram_ = nes.mapper->cart.prgRam; config.lastRom = path; SDL_SetWindowTitle(window, ("Emulador NES - " + gameName()).c_str()); message.clear(); paused = false; showScreen(Screen::Playing); return true. Ojo: saveBattery() usa el romPath anterior, así que asigna el nuevo romPath después de cargar y antes de leer el .sav.
- `saveBattery()`, `emulate(n)` y `pushAudio()`: igual que en main.cpp (usan lastSram_, waitRelease_ y frames_).
- `saveState()` y `loadState()`: igual que en `handleActions` de main.cpp, con los mismos avisos. Si !nes.loaded(), no hacen nada.
- `showGames()`: saveBattery(); games.scan(base + "Roms"); games.select(romPath); message.clear(); showScreen(Screen::Games).
- `showScreen(s)`: screen = s; audio.setPaused(s != Screen::Playing || paused); si s == Screen::Playing, waitRelease_ = true.
- `openSettings()`: si screen != Screen::Settings, settingsReturn_ = screen; showScreen(Screen::Settings).
- `closeSettings()`: config.save(base + "config.ini"); showScreen(settingsReturn_).
- `toggleFullscreen()`: config.fullscreen = !config.fullscreen; SDL_SetWindowFullscreen(window, config.fullscreen).
- `handleActions()` (cópialo tal cual):

```cpp
void App::handleActions() {
    const Actions& a = input.actions();
    if (a.fullscreen) toggleFullscreen();
    switch (screen) {
    case Screen::Playing:
        if (a.menu) { saveBattery(); showScreen(Screen::PauseMenu); break; }
        if (a.pause) { paused = !paused; audio.setPaused(paused); }
        if (a.reset) { nes.reset(); toast("Reiniciado"); }
        if (a.saveState) saveState();
        if (a.loadState) loadState();
        break;
    case Screen::PauseMenu:
        if ((a.back || a.menu) && !ui::capturesBack()) showScreen(Screen::Playing);
        break;
    case Screen::Settings:
        if ((a.back || a.menu) && !ui::capturesBack()) closeSettings();
        break;
    case Screen::Games:
        if ((a.back || a.menu) && nes.loaded()) { showScreen(Screen::Playing); break; }
        if (const std::string r = games.update(a); !r.empty()) openRom(r);
        break;
    }
}
```
