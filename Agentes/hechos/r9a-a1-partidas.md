<!-- pensar: 0 -->
# Encargo: ranuras, guardado automático y capturas en `src/app/app.cpp`

Lee SOLO `src/app/app.h`, `src/app/app.cpp`, `src/app/saves.h`, `src/app/files.h` y `src/app/ui/ui.h`. No abras nada más. Los `.h` ya están actualizados: NO los cambies. Escribe app.cpp completo con UN Write, conservando lo que ya hace y con estos cambios. Sin avisos con /W4. Comentarios en español.

Incluye además `"saves.h"`, `<cstdio>` y `<utility>`. En el namespace anónimo añade `constexpr int kTouchedFrames = 600;  // 10 s de juego` y, para no repetirlo, escribe siempre `base + "Partidas/"` como carpeta de `saves::slotPath`, `saves::autoPath` y `saves::latestSlot`.

## Funciones nuevas (cópialas tal cual)

```cpp
std::string App::statePath(int n) const {
    return saves::slotPath(base + "Partidas/", gameName(), n);
}

std::string App::slotDate(int n) const {
    SDL_PathInfo info{};
    SDL_DateTime d{};
    if (!nes.loaded() || !SDL_GetPathInfo(statePath(n).c_str(), &info)) return "";
    if (!SDL_TimeToDateTime(info.modify_time, &d, true)) return "";
    char text[32];
    std::snprintf(text, sizeof text, "%02d/%02d/%04d %02d:%02d", d.day, d.month, d.year, d.hour, d.minute);
    return text;
}

bool App::savePng(const std::string& path) const {
    std::error_code ec;
    std::filesystem::create_directories(toPath(path).parent_path(), ec);
    SDL_Surface* s = SDL_CreateSurfaceFrom(kScreenW, kScreenH, SDL_PIXELFORMAT_XRGB8888,
                                           const_cast<u32*>(nes.framebuffer()), kScreenW * 4);
    if (!s) return false;
    const bool ok = SDL_SavePNG(s, path.c_str());
    SDL_DestroySurface(s);
    return ok;
}

void App::closeGame() {
    saveProgress();  // primero el .sav: el automático debe quedar más nuevo
    if (config.autoSave && touched_ && nes.loaded())
        writeFileSafe(saves::autoPath(base + "Partidas/", gameName()), nes.saveState());
}

void App::screenshot() {
    if (!nes.loaded()) return;
    SDL_Time now = 0;
    SDL_DateTime d{};
    SDL_GetCurrentTime(&now);
    SDL_TimeToDateTime(now, &d, true);
    char stamp[40];
    std::snprintf(stamp, sizeof stamp, " %04d-%02d-%02d %02d-%02d-%02d-%03d",
                  d.year, d.month, d.day, d.hour, d.minute, d.second, d.nanosecond / 1000000);
    const bool ok = savePng(base + "Capturas/" + gameName() + stamp + ".png");
    toast(ok ? "Captura guardada" : "No se pudo guardar la captura");
}
```

## Cambios en lo que ya existe y el resto de funciones

- `saveAutoCover()`: si la portada no existe, `savePng(cover);` (ya no crea la superficie él).
- `openRom(path)`: la primera línea pasa a ser `closeGame();` (en vez de saveProgress). Cuando la carga va bien añade `slot = saves::latestSlot(base + "Partidas/", gameName()); undo_.clear(); touched_ = false;`. En vez de la última llamada `showScreen(Screen::Playing)` pon:
  `resumePending_ = config.autoSave && saves::canResume(saves::autoPath(base + "Partidas/", gameName()), savePath(".sav"));` y después `showScreen(Screen::Playing);`
- `showScreen(s)`: al principio `if (s == Screen::Playing && resumePending_) s = Screen::Resume;`. El resto igual.
- `resume(loadAuto)`: `resumePending_ = false;` y si `loadAuto`, lee con `readFile(saves::autoPath(...), kRomMax)`; si no está vacío y `nes.loadState(data)` → `touched_ = true;`, si no `toast("No se pudo continuar");`. Al final `showScreen(Screen::Playing);`
- `saveState()`: sin juego, vuelve. `writeFileSafe(statePath(slot), nes.saveState())`; si falla `toast("No se pudo guardar")` y vuelve. Después `savePng(statePath(slot) + ".png");` y `toast("Guardado en la ranura " + std::to_string(slot));`
- `loadState()`: sin juego, vuelve. Lee `statePath(slot)`; vacío → `toast("La ranura " + std::to_string(slot) + " está vacía")`. Guarda `std::vector<u8> before = nes.saveState();`; si `!nes.loadState(data)` → `toast("Ese estado no es de este juego")` y vuelve. `undo_ = std::move(before);` y `toast("Ranura " + std::to_string(slot) + " cargada");`
- `changeSlot(delta)`: `slot = (slot - 1 + delta + saves::kSlots) % saves::kSlots + 1;` `const std::string date = slotDate(slot);` `toast("Ranura " + std::to_string(slot) + (date.empty() ? " (vacía)" : " · " + date));`
- `undoLoad()`: si `undo_` está vacío, vuelve. Si `nes.loadState(undo_)` → `toast("Carga deshecha")`. `undo_.clear();`
- `openSlots(saving)`: `slotsSaving = saving; showScreen(Screen::Slots);`
- `handleActions()`: en el caso `Screen::Playing` añade `if (a.prevSlot) changeSlot(-1);`, `if (a.nextSlot) changeSlot(1);` e `if (a.screenshot) screenshot();`. Casos nuevos: `Screen::Slots`: `if ((a.back || a.menu) && !ui::capturesBack()) showScreen(Screen::PauseMenu);` y `Screen::Resume`: `if ((a.back || a.menu) && !ui::capturesBack()) showGames();`
- `emulate(n)`: después de sumar a coverFrames_, `if (coverFrames_ >= kTouchedFrames) touched_ = true;`
