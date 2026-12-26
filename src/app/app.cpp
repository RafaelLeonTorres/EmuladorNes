// Acciones de App: ROM, partidas, biblioteca, pantallas y emulación.
#include "app.h"

#include "files.h"
#include "saves.h"
#include "ui/ui.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <system_error>
#include <utility>

namespace nes {
namespace {

constexpr std::size_t kRomMax = 64u * 1024u * 1024u;   // tope de lectura de ROM/estado
constexpr int kTouchedFrames = 600;  // 10 s de juego

} // namespace

void App::toast(const std::string& text) {
    toastText = text;
    toastUntil = SDL_GetTicks() + 2000;
}

std::string App::gameName() const {
    return stemOf(romPath);
}

std::string App::savePath(const std::string& ext) const {
    return base + "Partidas/" + gameName() + ext;
}

std::string App::coverPath(const std::string& name) const {
    return base + "Portadas/" + name + ".png";
}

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

bool App::openRom(const std::string& path) {
    closeGame();   // usa el romPath anterior
    std::error_code ec;
    const std::string full = toUtf8(std::filesystem::absolute(toPath(path), ec).lexically_normal());
    const std::vector<u8> data = readFile(full, kRomMax);
    std::string error;
    if (data.empty() || !nes.load(data, error)) {
        message = error.empty() ? "No se pudo leer el archivo" : error;
        showScreen(Screen::Games);   // el juego anterior (si lo hay) sigue cargado
        return false;
    }
    romPath = full;   // antes de leer el .sav: savePath depende del juego nuevo
    if (nes.mapper->cart.battery) {
        const std::vector<u8> sav = readFile(savePath(".sav"), nes.mapper->cart.prgRam.size());
        if (sav.size() == nes.mapper->cart.prgRam.size()) nes.mapper->cart.prgRam = sav;
    }
    lastSram_ = nes.mapper->cart.prgRam;
    config.lastRom = full;
    playFrames_ = 0;
    coverFrames_ = 0;
    selected = full;
    library.recordPlay(full, static_cast<std::int64_t>(std::time(nullptr)), 0);
    library.saveData(base + "biblioteca.tsv");
    SDL_SetWindowTitle(window, ("Emulador NES - " + gameName()).c_str());
    message.clear();
    paused = false;
    slot = saves::latestSlot(base + "Partidas/", gameName());
    undo_.clear();
    touched_ = false;
    resumePending_ = config.autoSave && saves::canResume(saves::autoPath(base + "Partidas/", gameName()), savePath(".sav"));
    showScreen(Screen::Playing);   // deja waitRelease_ = true y reanuda el audio
    return true;
}

// Guarda la batería solo si la SRAM cambió desde el último guardado.
void App::saveBattery() {
    if (!nes.loaded() || !nes.mapper->cart.battery) return;
    const std::vector<u8>& sram = nes.mapper->cart.prgRam;
    if (sram == lastSram_) return;
    if (writeFileSafe(savePath(".sav"), sram)) lastSram_ = sram;
}

// Batería y tiempo jugado: los cuadros sueltos se guardan para la próxima vez.
void App::saveProgress() {
    saveBattery();
    if (!romPath.empty() && playFrames_ >= 60) {
        library.recordPlay(romPath, static_cast<std::int64_t>(std::time(nullptr)), playFrames_ / 60);
        playFrames_ %= 60;
        library.saveData(base + "biblioteca.tsv");
    }
}

void App::closeGame() {
    saveProgress();  // primero el .sav: el automático debe quedar más nuevo
    if (config.autoSave && touched_ && nes.loaded())
        writeFileSafe(saves::autoPath(base + "Partidas/", gameName()), nes.saveState());
}

void App::saveState() {
    if (!nes.loaded()) return;
    if (!writeFileSafe(statePath(slot), nes.saveState())) {
        toast("No se pudo guardar");
        return;
    }
    savePng(statePath(slot) + ".png");
    toast("Guardado en la ranura " + std::to_string(slot));
}

void App::loadState() {
    if (!nes.loaded()) return;
    const std::vector<u8> data = readFile(statePath(slot), kRomMax);
    if (data.empty()) {
        toast("La ranura " + std::to_string(slot) + " está vacía");
        return;
    }
    std::vector<u8> before = nes.saveState();
    if (!nes.loadState(data)) {
        toast("Ese estado no es de este juego");
        return;
    }
    undo_ = std::move(before);
    toast("Ranura " + std::to_string(slot) + " cargada");
}

void App::changeSlot(int delta) {
    slot = (slot - 1 + delta + saves::kSlots) % saves::kSlots + 1;
    const std::string date = slotDate(slot);
    toast("Ranura " + std::to_string(slot) + (date.empty() ? " (vacía)" : " · " + date));
}

void App::undoLoad() {
    if (undo_.empty()) return;
    if (nes.loadState(undo_)) toast("Carga deshecha");
    undo_.clear();
}

void App::openSlots(bool saving) {
    slotsSaving = saving;
    showScreen(Screen::Slots);
}

// Respuesta de la pantalla Resume: continuar donde se dejó o empezar de cero.
void App::resume(bool loadAuto) {
    resumePending_ = false;
    if (loadAuto) {
        const std::vector<u8> data = readFile(saves::autoPath(base + "Partidas/", gameName()), kRomMax);
        if (data.empty() || !nes.loadState(data)) toast("No se pudo continuar");
        else touched_ = true;
    }
    showScreen(Screen::Playing);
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

void App::rescan() {
    std::vector<std::string> folders{base + "Roms"};
    for (const std::string& folder : config.romFolders) folders.push_back(folder);
    library.scan(folders);
    ui::releaseCovers();
}

void App::showGames() {
    saveProgress();
    rescan();
    if (selected.empty()) selected = romPath;
    message.clear();
    showScreen(Screen::Games);
}

void App::toggleFavorite(const std::string& path) {
    library.toggleFavorite(path);
    library.saveData(base + "biblioteca.tsv");
}

// El callback puede llegar desde otro hilo de SDL; solo acumula rutas bajo el candado.
void App::addFolderDialog() {
    SDL_ShowOpenFolderDialog(
        [](void* userdata, const char* const* files, int) {
            App* app = static_cast<App*>(userdata);
            if (!files) return;
            const std::lock_guard<std::mutex> lock(app->dialogMutex_);
            for (; *files; ++files) app->dialogFolders_.emplace_back(*files);
        },
        this, window, nullptr, false);
}

void App::takeDialogFolders() {
    std::vector<std::string> folders;
    {
        const std::lock_guard<std::mutex> lock(dialogMutex_);
        folders.swap(dialogFolders_);
    }
    bool added = false;
    for (const std::string& folder : folders) {
        if (std::find(config.romFolders.begin(), config.romFolders.end(), folder) != config.romFolders.end())
            continue;
        config.romFolders.push_back(folder);
        added = true;
    }
    if (added) {
        config.save(base + "config.ini");
        rescan();
        toast("Carpeta añadida");
    }
}

void App::removeFolder(std::size_t index) {
    if (index >= config.romFolders.size()) return;
    config.romFolders.erase(config.romFolders.begin() + static_cast<std::ptrdiff_t>(index));
    config.save(base + "config.ini");
    rescan();
}

void App::showScreen(Screen s) {
    if (s == Screen::Playing && resumePending_) s = Screen::Resume;
    screen = s;
    audio.setPaused(s != Screen::Playing || paused);
    if (s == Screen::Playing) waitRelease_ = true;   // ignora los botones aún presionados hasta soltarlos
}

void App::openSettings() {
    if (screen != Screen::Settings) settingsReturn_ = screen;
    showScreen(Screen::Settings);
}

void App::closeSettings() {
    config.save(base + "config.ini");
    showScreen(settingsReturn_);
}

void App::toggleFullscreen() {
    config.fullscreen = !config.fullscreen;
    SDL_SetWindowFullscreen(window, config.fullscreen);
}

// Pregunta antes de salir salvo que ya se preguntara o no esté activado.
void App::requestExit() {
    if (!config.confirmExit || askExit) { running = false; return; }
    askExit = true;
    if (screen == Screen::Playing) showScreen(Screen::PauseMenu);
}

// Portada automática: captura lo que se ve a los 30 s; nunca pisa una portada existente.
void App::saveAutoCover() {
    const std::string cover = coverPath(gameName());
    std::error_code ec;
    if (std::filesystem::exists(toPath(cover), ec)) return;
    savePng(cover);
}

void App::handleActions() {
    const Actions& a = input.actions();
    if (a.fullscreen) toggleFullscreen();
    if (askExit) return;   // con la pregunta abierta solo actúa ImGui
    switch (screen) {
    case Screen::Playing:
        if (a.menu) { saveBattery(); showScreen(Screen::PauseMenu); break; }
        if (a.pause) { paused = !paused; audio.setPaused(paused); }
        if (a.reset) { nes.reset(); toast("Reiniciado"); }
        if (a.saveState) saveState();
        if (a.loadState) loadState();
        if (a.prevSlot) changeSlot(-1);
        if (a.nextSlot) changeSlot(1);
        if (a.screenshot) screenshot();
        break;
    case Screen::PauseMenu:
        if ((a.back || a.menu) && !ui::capturesBack()) showScreen(Screen::Playing);
        break;
    case Screen::Settings:
        if ((a.back || a.menu) && !ui::capturesBack()) closeSettings();
        break;
    case Screen::Games:
        if ((a.back || a.menu) && nes.loaded() && !ui::capturesBack()) showScreen(Screen::Playing);
        break;
    case Screen::Slots:
        if ((a.back || a.menu) && !ui::capturesBack()) showScreen(Screen::PauseMenu);
        break;
    case Screen::Resume:
        if ((a.back || a.menu) && !ui::capturesBack()) showGames();
        break;
    }
}

void App::emulate(int n) {
    u8 b0 = input.buttons(0), b1 = input.buttons(1);
    if (waitRelease_) {
        if ((b0 | b1) == 0) waitRelease_ = false;
        else b0 = b1 = 0;   // el botón que cambió de pantalla aún no se soltó: no pasa al juego
    }
    nes.setButtons(0, b0);
    nes.setButtons(1, b1);
    nes.audio.setRate(audio.targetRate());
    std::vector<float> discarded;
    for (int i = 0; i < n; ++i) {
        nes.runFrame();
        if (i + 1 < n) nes.audio.drain(discarded);   // en turbo se descarta el sonido intermedio
    }
    playFrames_ += n;
    const int before = coverFrames_;
    coverFrames_ += n;
    if (coverFrames_ >= kTouchedFrames) touched_ = true;
    if (before < 1800 && coverFrames_ >= 1800) saveAutoCover();  // a los 30 s de juego
    if (++frames_ % 1800 == 0) saveProgress();
}

void App::pushAudio() {
    std::vector<float> samples;
    nes.audio.drain(samples);
    audio.push(samples, config.volume);
}

} // namespace nes
