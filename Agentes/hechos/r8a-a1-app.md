<!-- pensar: 0 -->
# Encargo: biblioteca en `src/app/app.cpp` y opciones nuevas en `src/app/config.cpp`

Lee SOLO `src/app/app.h`, `src/app/app.cpp`, `src/app/config.h`, `src/app/config.cpp`, `src/app/library.h`, `src/app/files.h` y `src/app/ui/ui.h`. No abras nada más. Los `.h` ya están actualizados: NO los cambies. Escribe primero app.cpp y después config.cpp, cada uno completo con un Write. Sin avisos con /W4. Comentarios en español.

## src/app/app.cpp
Reescríbelo conservando lo que ya hace, con estos cambios. `games` (RomMenu) ya no existe.

- Incluye además `<algorithm>`, `<ctime>`, `<system_error>`, `<cstdint>`.
- `coverPath(name)`: `return base + "Portadas/" + name + ".png";`
- `openRom(path)`:
  - Primero `saveProgress();` (antes llamaba a saveBattery).
  - Pasa la ruta a absoluta: `std::error_code ec;` y `const std::string full = toUtf8(std::filesystem::absolute(toPath(path), ec).lexically_normal());`. Usa `full` en todo lo demás (lectura, romPath, config.lastRom, biblioteca).
  - Si la carga va bien, además de lo de ahora: `playFrames_ = 0; coverFrames_ = 0; selected = full;`, `library.recordPlay(full, static_cast<std::int64_t>(std::time(nullptr)), 0);` y `library.saveData(base + "biblioteca.tsv");`
- `saveProgress()`: `saveBattery();` y si `!romPath.empty() && playFrames_ >= 60`: `library.recordPlay(romPath, static_cast<std::int64_t>(std::time(nullptr)), playFrames_ / 60); playFrames_ %= 60; library.saveData(base + "biblioteca.tsv");`
- `rescan()`: `std::vector<std::string> folders{base + "Roms"};`, añade las de config.romFolders, `library.scan(folders); ui::releaseCovers();`
- `showGames()`: `saveProgress(); rescan(); if (selected.empty()) selected = romPath; message.clear(); showScreen(Screen::Games);`
- `toggleFavorite(path)`: `library.toggleFavorite(path); library.saveData(base + "biblioteca.tsv");`
- `addFolderDialog()`:
```cpp
SDL_ShowOpenFolderDialog(
    [](void* userdata, const char* const* files, int) {
        App* app = static_cast<App*>(userdata);
        if (!files) return;
        const std::lock_guard<std::mutex> lock(app->dialogMutex_);
        for (; *files; ++files) app->dialogFolders_.emplace_back(*files);
    },
    this, window, nullptr, false);
```
- `takeDialogFolders()`: declara `std::vector<std::string> folders;`, con un lock_guard de dialogMutex_ haz `folders.swap(dialogFolders_);` y, ya sin candado, añade a config.romFolders las que no estén (std::find). Si añadió alguna: `config.save(base + "config.ini"); rescan(); toast("Carpeta añadida");`
- `removeFolder(index)`: si `index < config.romFolders.size()`: borra ese elemento, `config.save(base + "config.ini"); rescan();`
- `requestExit()`: `if (!config.confirmExit || askExit) { running = false; return; } askExit = true; if (screen == Screen::Playing) showScreen(Screen::PauseMenu);`
- `saveAutoCover()`: `const std::string cover = coverPath(gameName());`. Si ya existe (std::filesystem::exists con error_code), vuelve. Si no: `std::filesystem::create_directories(toPath(cover).parent_path(), ec);`, crea `SDL_Surface* s = SDL_CreateSurfaceFrom(kScreenW, kScreenH, SDL_PIXELFORMAT_XRGB8888, const_cast<u32*>(nes.framebuffer()), kScreenW * 4);` y, si `s`, `SDL_SavePNG(s, cover.c_str()); SDL_DestroySurface(s);`
- `handleActions()`: igual que ahora, salvo: justo después de atender `a.fullscreen`, `if (askExit) return;`. El caso `Screen::Games` queda solo en `if ((a.back || a.menu) && nes.loaded() && !ui::capturesBack()) showScreen(Screen::Playing);`
- `emulate(n)`: igual que ahora, pero en vez del saveBattery periódico, al final:
```cpp
playFrames_ += n;
const int before = coverFrames_;
coverFrames_ += n;
if (before < 1800 && coverFrames_ >= 1800) saveAutoCover();  // a los 30 s de juego
if (++frames_ % 1800 == 0) saveProgress();
```

## src/app/config.cpp
Mismo estilo que ahora. El resto de claves no cambia.
- `load`: antes del bucle `romFolders.clear();`. En la sección "general": `confirmar_salida` (parseBool → confirmExit) y `al_abrir` ("biblioteca" → startInLibrary = true; "juego" → false; otro valor se ignora). Sección nueva "biblioteca": `vista` ("cuadricula" → libraryGrid = true; "lista" → false), `orden` (parseInt, std::clamp 0..2 → librarySort) y `carpeta`, que puede repetirse: cada línea hace `romFolders.push_back(value)`.
- `save`: en [general] escribe también `al_abrir` y `confirmar_salida`. Después de esa sección escribe `; Biblioteca`, `[biblioteca]`, `vista`, `orden` y una línea `carpeta = <ruta>` por cada carpeta.
