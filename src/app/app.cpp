// Acciones de App: ROM, partidas, biblioteca, pantallas y emulación.
#include "app.h"

#include "files.h"
#include "saves.h"
#include "ui/ui.h"

#include <algorithm>
#include <array>
#include <cstdint>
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
    rewind_.clear();
    sinceSnapshot_ = 0;
    loadCheats();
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
    if (s != Screen::Settings) input.beginCapture(Capture::None);  // solo se reasigna en Ajustes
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

// Paleta y límite de sprites. Una paleta que no se pueda usar deja la integrada.
void App::applyVideo() {
    nes.ppu.spriteLimit = config.spriteLimit;
    std::vector<u8> pal;
    if (!config.palette.empty()) pal = readFile(base + "Paletas/" + config.palette, 1536);
    if (!nes.ppu.setPalette(pal) || (pal.empty() && !config.palette.empty())) {
        nes.ppu.setPalette({});
        toast("No se pudo usar la paleta " + config.palette);
    }
}

void App::applyAudio() {
    std::array<float, 5> volumes{};
    for (std::size_t i = 0; i < volumes.size(); ++i) volumes[i] = static_cast<float>(config.channelVolume[i]) / 100.0f;
    nes.apu.setVolumes(volumes);
}

void App::reopenAudio() {
    if (!audio.open(config.audioLatencyMs, config.audioDevice)) toast("No se pudo abrir la salida de sonido");
    audio.setPaused(screen != Screen::Playing || paused);
}

void App::applyRewind() {
    rewind_.setCapacity(static_cast<std::size_t>(config.rewindSeconds) * 30);  // un estado cada dos cuadros
}

void App::loadCheats() {
    cheatList = cheats::load(base + "Trucos/" + gameName() + ".txt");
    nes.cheats = cheats::active(cheatList);
}

void App::setCheats(std::vector<CheatEntry> list) {
    cheatList = std::move(list);
    nes.cheats = cheats::active(cheatList);
    if (!cheats::save(base + "Trucos/" + gameName() + ".txt", cheatList)) toast("No se pudieron guardar los trucos");
}

void App::stepFrame() {
    paused = true;
    audio.setPaused(true);
    nes.audioOn = false;  // un cuadro suelto sonaría como un chasquido al seguir
    emulate(1);
    nes.audioOn = true;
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
        if (a.frameStep) stepFrame();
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
    case Screen::Cheats:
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
    if (input.rewinding() && rewind_.enabled()) {
        std::vector<u8> state;
        if (rewind_.pop(state) && nes.loadState(state, false)) {
            nes.audioOn = false;
            nes.runFrame();   // el estado no lleva imagen: un cuadro la vuelve a dibujar
            nes.audioOn = true;
        }
        sinceSnapshot_ = 0;
        return;
    }
    // A cámara lenta cada cuadro dura más, así que su sonido se estira.
    const double stretch = n == 1 && input.slowMotion() ? 100.0 / config.slowPercent : 1.0;
    nes.audio.setRate(audio.targetRate() * stretch);
    std::vector<float> discarded;
    for (int i = 0; i < n; ++i) {
        nes.runFrame();
        if (i + 1 < n) nes.audio.drain(discarded);   // en turbo se descarta el sonido intermedio
        if (rewind_.enabled() && ++sinceSnapshot_ >= 2) {
            sinceSnapshot_ = 0;
            rewind_.push(nes.saveState(false));
        }
    }
    // Run-ahead: se adelanta N cuadros en silencio y se vuelve atrás. El estado no lleva imagen,
    // así que en pantalla queda la adelantada y el juego responde N cuadros antes.
    if (n == 1 && config.runAhead > 0) {
        const std::vector<u8> real = nes.saveState(false);
        const bool sound = nes.audioOn;
        nes.audioOn = false;
        for (int i = 0; i < config.runAhead; ++i) nes.runFrame();
        nes.audioOn = sound;
        nes.loadState(real, false);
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
    audio.push(samples, config.mute ? 0.0f : config.volume);
}

} // namespace nes
