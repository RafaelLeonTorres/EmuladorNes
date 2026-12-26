// Ventana, ciclo principal y unión del emulador con SDL 3.
#include "audio.h"
#include "config.h"
#include "input.h"
#include "menu.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "../core/nes.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace nes {
namespace {

constexpr std::size_t kRomMax = 64u * 1024u * 1024u;   // tope de lectura de ROM/estado

// Rutas UTF-8 <-> std::filesystem (en Windows filesystem espera UTF-16).
std::filesystem::path toPath(const std::string& s) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(s.data()), s.size()));
}

std::string toUtf8(const std::filesystem::path& p) {
    const std::u8string u = p.u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}

// Nombre del archivo sin extensión.
std::string stemOf(const std::string& path) {
    return toUtf8(toPath(path).filename().stem());
}

std::vector<u8> readFile(const std::string& path, std::size_t limit) {
    std::error_code ec;
    if (std::filesystem::file_size(toPath(path), ec) > limit) return {};
    std::ifstream f(toPath(path), std::ios::binary | std::ios::ate);
    if (!f) return {};
    const std::streamsize size = f.tellg();
    if (size <= 0 || static_cast<std::size_t>(size) > limit) return {};
    f.seekg(0);
    std::vector<u8> data(static_cast<std::size_t>(size));
    if (!f.read(reinterpret_cast<char*>(data.data()), size)) return {};
    return data;
}

// Escribe en un .tmp, comprueba el tamaño y renombra sobre el destino.
bool writeFileSafe(const std::string& path, const std::vector<u8>& bytes) {
    if (bytes.empty()) return false;
    std::error_code ec;
    const std::filesystem::path p = toPath(path);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path(), ec);
    std::filesystem::path tmp = p;
    tmp += ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        f.close();
        if (!f) return false;
    }
    if (std::filesystem::file_size(tmp, ec) != bytes.size()) {
        std::filesystem::remove(tmp, ec);
        return false;
    }
    std::filesystem::rename(tmp, p, ec);
    if (ec) {
        std::filesystem::remove(tmp, ec);
        return false;
    }
    return true;
}

// Todo el estado mutable del programa vive en App.
struct App {
    Config config;
    Input input{config};
    AudioOut audio;
    RomMenu menu;
    Nes nes;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    std::string base, romPath, menuMessage, toastText;
    std::vector<u8> lastSram;   // última SRAM escrita en el .sav
    Uint64 toastUntil = 0;
    bool running = true, inMenu = false, paused = false;
    bool waitRelease = false, menuJustOpened = false;
    int frames = 0;

    std::string savePath(const std::string& ext) const {
        return base + "Partidas/" + stemOf(romPath) + ext;
    }

    void toast(const std::string& texto) {
        toastText = texto;
        toastUntil = SDL_GetTicks() + 2000;
    }

    // Guarda la batería solo si la SRAM cambió desde el último guardado.
    void saveBattery() {
        if (!nes.loaded() || !nes.mapper->cart.battery) return;
        const std::vector<u8>& sram = nes.mapper->cart.prgRam;
        if (sram == lastSram) return;
        if (writeFileSafe(savePath(".sav"), sram)) lastSram = sram;
    }

    bool openRom(const std::string& path) {
        saveBattery();
        const std::vector<u8> data = readFile(path, kRomMax);
        std::string error;
        if (data.empty() || !nes.load(data, error)) {
            menuMessage = error.empty() ? "No se pudo leer el archivo" : error;
            inMenu = true;
            audio.setPaused(true);     // el juego anterior (si lo hay) sigue cargado
            menuJustOpened = true;
            return false;
        }
        if (nes.mapper->cart.battery) {
            const std::vector<u8> sav = readFile(savePath(".sav"), nes.mapper->cart.prgRam.size());
            if (sav.size() == nes.mapper->cart.prgRam.size()) nes.mapper->cart.prgRam = sav;
        }
        lastSram = nes.mapper->cart.prgRam;
        romPath = path;
        config.lastRom = path;
        const std::string title = "Emulador NES - " + stemOf(path);
        SDL_SetWindowTitle(window, title.c_str());
        inMenu = false;
        paused = false;
        waitRelease = true;   // ignora los botones aún presionados hasta soltarlos
        audio.setPaused(false);
        return true;
    }

    void pollEvents() {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            const int padsBefore = input.padCount();
            input.handleEvent(e);
            const int padsAfter = input.padCount();
            if (padsAfter > padsBefore) toast(std::string("Mando conectado: ") + input.padName(padsAfter - 1));
            else if (padsAfter < padsBefore) toast("Mando desconectado");
            if (e.type == SDL_EVENT_QUIT) running = false;
            else if (e.type == SDL_EVENT_DROP_FILE) openRom(e.drop.data);
        }
    }

    void handleActions() {
        const Actions& a = input.actions();
        if (a.fullscreen) {
            config.fullscreen = !config.fullscreen;
            SDL_SetWindowFullscreen(window, config.fullscreen);
        }
        if (inMenu) return;   // el menú procesa sus propias acciones
        if (a.menu) {
            saveBattery();
            menu.scan(base + "Roms");
            menu.select(romPath);
            menuMessage.clear();
            inMenu = true;
            menuJustOpened = true;
            audio.setPaused(true);
            return;
        }
        if (a.pause) {
            paused = !paused;
            audio.setPaused(paused);
        }
        if (a.reset) {
            nes.reset();
            toast("Reiniciado");
        }
        if (a.saveState) {
            const bool ok = writeFileSafe(savePath(".estado"), nes.saveState());
            toast(ok ? "Estado guardado" : "No se pudo guardar");
        }
        if (a.loadState) {
            const std::vector<u8> data = readFile(savePath(".estado"), kRomMax);
            if (data.empty()) toast("No hay estado guardado");
            else if (nes.loadState(data)) toast("Estado cargado");
            else toast("Ese estado no es de este juego");
        }
    }

    void updateMenu() {
        if (menuJustOpened) {   // el mismo LB+RB o Esc que abrió el menú no lo cierra este cuadro
            menuJustOpened = false;
        } else {
            const Actions& a = input.actions();
            if ((a.back || a.menu) && nes.loaded()) {
                inMenu = false;
                waitRelease = true;
                audio.setPaused(paused);
            } else {
                const std::string r = menu.update(a);
                if (!r.empty()) openRom(r);   // si falla, el error queda en menuMessage y se sigue en el menú
            }
        }
        menu.draw(renderer, input, menuMessage);
    }

    void emulate(int n) {
        u8 b0 = input.buttons(0), b1 = input.buttons(1);
        if (waitRelease) {
            if ((b0 | b1) == 0) waitRelease = false;
            else b0 = b1 = 0;   // el botón que abrió el menú aún no se soltó: no pasa al juego
        }
        nes.setButtons(0, b0);
        nes.setButtons(1, b1);
        nes.audio.setRate(audio.targetRate());
        std::vector<float> discarded;
        for (int i = 0; i < n; ++i) {
            nes.runFrame();
            if (i + 1 < n) nes.audio.drain(discarded);   // en turbo se descarta el sonido intermedio
        }
        if (++frames % 1800 == 0) saveBattery();
    }

    void pushAudio() {
        std::vector<float> samples;
        nes.audio.drain(samples);
        audio.push(samples, config.volume);
    }

    // SDL_RenderDebugText solo dibuja ASCII: lo demás se cambia por '?'.
    static std::string ascii(const std::string& s) {
        std::string out;
        for (const unsigned char c : s)
            if (c < 0x80) out += static_cast<char>(c);
            else if (c >= 0xC0) out += '?';
        return out;
    }

    void drawOverlay(const std::string& text) {
        const std::string t = ascii(text);
        int outW = 0, outH = 0;
        SDL_GetCurrentRenderOutputSize(renderer, &outW, &outH);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180);
        const SDL_FRect box{16.0f, static_cast<float>(outH) - 48.0f, static_cast<float>(t.size()) * 16.0f + 16.0f, 32.0f};
        SDL_RenderFillRect(renderer, &box);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_SetRenderScale(renderer, 2.0f, 2.0f);
        SDL_RenderDebugText(renderer, (box.x + 8.0f) / 2.0f, (box.y + 8.0f) / 2.0f, t.c_str());
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    }

    void drawGame() {
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        if (nes.loaded()) {
            SDL_UpdateTexture(texture, nullptr, nes.framebuffer(), kScreenW * 4);
            int outW = 0, outH = 0;
            SDL_GetCurrentRenderOutputSize(renderer, &outW, &outH);
            const double aspect = (config.tvAspect ? 256.0 * 8.0 / 7.0 : 256.0) / 240.0;
            int w = outW, h = static_cast<int>(static_cast<double>(outW) / aspect);
            if (h > outH) {
                h = outH;
                w = static_cast<int>(static_cast<double>(outH) * aspect);
            }
            const SDL_FRect dst{static_cast<float>((outW - w) / 2), static_cast<float>((outH - h) / 2),
                                static_cast<float>(w), static_cast<float>(h)};
            SDL_RenderTexture(renderer, texture, nullptr, &dst);
        }

        if (paused) drawOverlay("Pausa  (P para seguir)");
        else if (!toastText.empty() && SDL_GetTicks() < toastUntil) drawOverlay(toastText);
    }
};

} // namespace
} // namespace nes

using namespace nes;

int main(int argc, char** argv) {
    int autotestFrames = 0;
    std::string argRom;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--autotest" && i + 1 < argc) { autotestFrames = std::atoi(argv[++i]); }
        else if (argRom.empty() && !a.empty() && a[0] != '-') argRom = a;
    }

    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "No se pudo iniciar SDL", SDL_GetError(), nullptr);
        return 1;
    }

    // Bloque interno: Input y AudioOut deben destruirse antes de SDL_Quit.
    int exitCode = 0;
    {
        App app;
        app.base = SDL_GetBasePath();   // ya termina en separador

        if (!app.config.load(app.base + "config.ini")) app.config.save(app.base + "config.ini");

        const int width = (app.config.tvAspect ? 256 * app.config.windowScale * 8 / 7 : 256 * app.config.windowScale);
        const int height = 240 * app.config.windowScale;
        if (!SDL_CreateWindowAndRenderer("Emulador NES", width, height,
                                         SDL_WINDOW_RESIZABLE | (app.config.fullscreen ? SDL_WINDOW_FULLSCREEN : 0),
                                         &app.window, &app.renderer)) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "No se pudo crear la ventana", SDL_GetError(), nullptr);
            return 1;
        }
        SDL_SetRenderVSync(app.renderer, 0);
        app.texture = SDL_CreateTexture(app.renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING,
                                        kScreenW, kScreenH);
        SDL_SetTextureScaleMode(app.texture, app.config.smooth ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);

        if (!app.audio.open(app.config.audioLatencyMs)) { /* sigue sin sonido */ }
        app.menu.scan(app.base + "Roms");

        // ROM inicial: argumento, luego la última jugada si existe.
        std::error_code ec;
        if (!argRom.empty()) app.openRom(argRom);
        else if (!app.config.lastRom.empty() && std::filesystem::exists(toPath(app.config.lastRom), ec))
            app.openRom(app.config.lastRom);
        else app.inMenu = true;

        if (autotestFrames > 0) {
            std::vector<float> discarded;
            for (int i = 0; i < autotestFrames && app.nes.loaded(); ++i) {
                app.pollEvents();
                app.input.update();
                app.nes.setButtons(0, app.input.buttons(0));
                app.nes.setButtons(1, app.input.buttons(1));
                app.nes.runFrame();
                app.drawGame();
                SDL_RenderPresent(app.renderer);
                discarded.clear();
                app.nes.audio.drain(discarded);
            }
            std::printf("frames=%d pads=%d rom=%s\n", autotestFrames, app.input.padCount(), stemOf(app.romPath).c_str());
            std::fflush(stdout);
            exitCode = app.nes.loaded() ? 0 : 2;
            app.running = false;
        }

        const double period = 1e9 / kFrameHz;
        double next = static_cast<double>(SDL_GetTicksNS());
        while (app.running) {
            const bool turbo = app.input.fastForward() && !app.inMenu && !app.paused;
            const double now = static_cast<double>(SDL_GetTicksNS());
            if (turbo) next = now;
            else {
                next += period;
                if (now - next > 3 * period) next = now;  // muy atrasado: vuelve a empezar la cuenta
                else if (next > now) SDL_DelayPrecise(static_cast<Uint64>(next - now));
            }
            app.pollEvents();
            app.input.update();  // el control se lee justo antes de emular: mínima latencia
            app.handleActions();
            if (app.inMenu) app.updateMenu();
            else {
                if (!app.paused) app.emulate(turbo ? 4 : 1);
                app.drawGame();
            }
            SDL_RenderPresent(app.renderer);
            app.pushAudio();
        }

        app.saveBattery();
        if (autotestFrames == 0) app.config.save(app.base + "config.ini");
        SDL_DestroyTexture(app.texture);
        SDL_DestroyRenderer(app.renderer);
        SDL_DestroyWindow(app.window);
    }
    SDL_Quit();
    return exitCode;
}
