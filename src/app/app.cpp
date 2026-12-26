// Acciones de App: ROM, partidas, pantallas y emulación.
#include "app.h"

#include "files.h"
#include "ui/ui.h"

#include <filesystem>

namespace nes {
namespace {

constexpr std::size_t kRomMax = 64u * 1024u * 1024u;   // tope de lectura de ROM/estado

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

bool App::openRom(const std::string& path) {
    saveBattery();   // usa el romPath anterior
    const std::vector<u8> data = readFile(path, kRomMax);
    std::string error;
    if (data.empty() || !nes.load(data, error)) {
        message = error.empty() ? "No se pudo leer el archivo" : error;
        showScreen(Screen::Games);   // el juego anterior (si lo hay) sigue cargado
        return false;
    }
    romPath = path;   // antes de leer el .sav: savePath depende del juego nuevo
    if (nes.mapper->cart.battery) {
        const std::vector<u8> sav = readFile(savePath(".sav"), nes.mapper->cart.prgRam.size());
        if (sav.size() == nes.mapper->cart.prgRam.size()) nes.mapper->cart.prgRam = sav;
    }
    lastSram_ = nes.mapper->cart.prgRam;
    config.lastRom = path;
    SDL_SetWindowTitle(window, ("Emulador NES - " + gameName()).c_str());
    message.clear();
    paused = false;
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

void App::saveState() {
    if (!nes.loaded()) return;
    const bool ok = writeFileSafe(savePath(".estado"), nes.saveState());
    toast(ok ? "Estado guardado" : "No se pudo guardar");
}

void App::loadState() {
    if (!nes.loaded()) return;
    const std::vector<u8> data = readFile(savePath(".estado"), kRomMax);
    if (data.empty()) toast("No hay estado guardado");
    else if (nes.loadState(data)) toast("Estado cargado");
    else toast("Ese estado no es de este juego");
}

void App::showGames() {
    saveBattery();
    games.scan(base + "Roms");
    games.select(romPath);
    message.clear();
    showScreen(Screen::Games);
}

void App::showScreen(Screen s) {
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
    if (++frames_ % 1800 == 0) saveBattery();
}

void App::pushAudio() {
    std::vector<float> samples;
    nes.audio.drain(samples);
    audio.push(samples, config.volume);
}

} // namespace nes
