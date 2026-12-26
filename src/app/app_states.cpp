// Acciones de App sobre partidas guardadas y capturas.
#include "app.h"

#include "files.h"
#include "saves.h"

#include <cstdio>
#include <filesystem>
#include <system_error>
#include <utility>

namespace nes {
namespace {

constexpr std::size_t kStateMax = 64u * 1024u * 1024u;  // tope de lectura de un estado

} // namespace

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
    const std::vector<u8> data = readFile(statePath(slot), kStateMax);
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
        const std::vector<u8> data = readFile(saves::autoPath(base + "Partidas/", gameName()), kStateMax);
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

// Portada automática: captura lo que se ve a los 30 s; nunca pisa una portada existente.
void App::saveAutoCover() {
    const std::string cover = coverPath(gameName());
    std::error_code ec;
    if (std::filesystem::exists(toPath(cover), ec)) return;
    savePng(cover);
}

} // namespace nes
