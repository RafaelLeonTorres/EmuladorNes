// Arranque, eventos, dibujo del cuadro y ciclo principal. La lógica vive en App (app.cpp).
#include "app.h"
#include "files.h"
#include "ui/ui.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

namespace nes {
namespace {

void pollEvents(App& app) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        // Alt+Enter es pantalla completa: ImGui no debe verlo, o además activaría el botón enfocado.
        if (!(e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_RETURN && (e.key.mod & SDL_KMOD_ALT)))
            ui::processEvent(e);
        const int before = app.input.padCount();
        app.input.handleEvent(e);
        const int after = app.input.padCount();
        if (after > before) app.toast(std::string("Mando conectado: ") + app.input.padName(after - 1));
        else if (after < before) app.toast("Mando desconectado");
        if (e.type == SDL_EVENT_QUIT) app.requestExit();
        else if (e.type == SDL_EVENT_DROP_FILE) app.openRom(e.drop.data);
        else if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST && app.config.pauseOnFocusLoss && app.screen == Screen::Playing)
            app.showScreen(Screen::PauseMenu);
    }
}

void drawFrame(App& app) {
    SDL_SetRenderDrawColor(app.renderer, 0, 0, 0, 255);
    SDL_RenderClear(app.renderer);
    if (app.screen != Screen::Games && app.nes.loaded()) app.video.draw(app.nes.framebuffer(), app.config);
    ui::begin();
    ui::setNavigation(app.input.capturing() == Capture::None);  // al reasignar, la pulsación no mueve menús
    if (app.config.showFps && app.screen == Screen::Playing && app.fps > 0) ui::drawFps(app.fps);
    if (app.screen == Screen::Games) ui::drawLibrary(app);
    else if (app.screen == Screen::PauseMenu) ui::drawPauseMenu(app);
    else if (app.screen == Screen::Settings) ui::drawSettings(app);
    else if (app.screen == Screen::Slots) ui::drawSlots(app);
    else if (app.screen == Screen::Resume) ui::drawResume(app);
    else if (app.screen == Screen::Cheats) ui::drawCheats(app);
    // En la biblioteca y en Ajustes el aviso va arriba: abajo taparía datos o botones.
    const bool top = app.screen == Screen::Games || app.screen == Screen::Settings || app.screen == Screen::Cheats;
    if (app.paused && app.screen == Screen::Playing) ui::drawToast("Pausa  (P para seguir)", top);
    else if (SDL_GetTicks() < app.toastUntil) ui::drawToast(app.toastText, top);
    ui::drawExitConfirm(app);
    ui::end(app.renderer);
}

// Cuadros emulados por segundo. Fuera del juego se reinicia la cuenta: al volver no marca 0.
void countFps(App& app, int frames) {
    static Uint64 since = SDL_GetTicks();
    static int count = 0;
    const Uint64 now = SDL_GetTicks();
    if (app.screen != Screen::Playing || app.paused) {
        since = now;
        count = 0;
        return;
    }
    count += frames;
    if (const Uint64 ms = now - since; ms >= 1000) {
        app.fps = static_cast<int>((static_cast<Uint64>(count) * 1000 + ms / 2) / ms);
        since = now;
        count = 0;
    }
}

// Un paso del ciclo, sin presentar: eventos, mando, acciones, emulación y dibujo.
void step(App& app, int frames) {
    pollEvents(app);
    app.input.update();  // el control se lee justo antes de emular: mínima latencia
    app.takeDialogFolders();
    app.handleActions();
    if (app.screen == Screen::Playing && !app.paused) app.emulate(frames);
    countFps(app, frames);
    drawFrame(app);
}

// Avance rápido: varios cuadros por vuelta. Cámara lenta: vueltas más largas.
struct Pace {
    int frames = 1;
    double stretch = 1.0;
};

Pace pace(const App& app) {
    Pace p;
    if (app.screen != Screen::Playing || app.paused || app.input.rewinding()) return p;
    if (app.input.fastForward()) p.frames = app.config.fastSpeed;
    else if (app.input.slowMotion()) p.stretch = 100.0 / app.config.slowPercent;
    return p;
}

const char* screenName(Screen s) {
    switch (s) {
    case Screen::Games: return "games";
    case Screen::Playing: return "play";
    case Screen::PauseMenu: return "pause";
    case Screen::Settings: return "settings";
    case Screen::Slots: return "slots";
    case Screen::Resume: return "resume";
    case Screen::Cheats: return "cheats";
    }
    return "?";
}

// Mando virtual para probar los menús: --pad "leftshoulder+rightshoulder dpdown a" (nombres de SDL).
// "key:R*40" mantiene la pulsación 40 cuadros. Imprime la pantalla y el cuadro de la consola tras cada paso.
void playPadScript(App& app, const std::string& script) {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.name = "Mando de prueba";
    const SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
    SDL_Joystick* joy = SDL_OpenJoystick(id);
    if (!joy) {
        std::printf("sin mando virtual: %s\n", SDL_GetError());
        return;
    }
    for (int a = 0; a < SDL_GAMEPAD_AXIS_COUNT; ++a)  // un gatillo suelto vale -32768
        SDL_SetJoystickVirtualAxis(joy, a, a >= SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? -32768 : 0);

    std::vector<float> discarded;
    auto run = [&](int n) {
        for (int i = 0; i < n; ++i) {
            step(app, pace(app).frames);
            SDL_RenderPresent(app.renderer);
            discarded.clear();
            app.nes.audio.drain(discarded);
            SDL_Delay(16);  // a ritmo real: los temporizadores de ImGui y la repetición cuentan milisegundos
        }
    };
    run(3);
    std::istringstream tokens(script);
    for (std::string token; tokens >> token;) {
        const std::string typed = token;
        int hold = 3;
        if (const auto star = token.find('*'); star != std::string::npos) {
            hold = std::atoi(token.c_str() + star + 1);
            token.resize(star);
        }
        std::vector<SDL_GamepadButton> buttons;
        std::vector<int> triggers;  // son ejes, no botones
        SDL_Scancode key = SDL_SCANCODE_UNKNOWN;
        std::istringstream parts(token);
        for (std::string name; std::getline(parts, name, '+');) {
            if (name.starts_with("key:")) key = SDL_GetScancodeFromName(name.c_str() + 4);
            else if (name == "lefttrigger") triggers.push_back(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
            else if (name == "righttrigger") triggers.push_back(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
            else buttons.push_back(SDL_GetGamepadButtonFromString(name.c_str()));
        }
        // SDL no tiene teclado virtual: la prueba escribe en el estado que lee Input.
        bool* keys = const_cast<bool*>(SDL_GetKeyboardState(nullptr));
        for (const SDL_GamepadButton b : buttons) SDL_SetJoystickVirtualButton(joy, b, true);
        for (const int a : triggers) SDL_SetJoystickVirtualAxis(joy, a, 32767);
        if (key != SDL_SCANCODE_UNKNOWN) keys[key] = true;
        run(hold);
        for (const SDL_GamepadButton b : buttons) SDL_SetJoystickVirtualButton(joy, b, false);
        for (const int a : triggers) SDL_SetJoystickVirtualAxis(joy, a, -32768);
        if (key != SDL_SCANCODE_UNKNOWN) keys[key] = false;
        run(3);
        std::printf("%s -> %s cuadro=%llu%s\n", typed.c_str(), screenName(app.screen),
                    static_cast<unsigned long long>(app.nes.ppu.frameCount), app.running ? "" : " (sale)");
    }
    // El mando se queda conectado (SDL_Quit lo libera) para que la captura no muestre "Mando desconectado".
}

} // namespace
} // namespace nes

using namespace nes;

int main(int argc, char** argv) {
    int autotestFrames = 0;
    std::string argRom, shot, screenArg, padScript;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--autotest" && i + 1 < argc) autotestFrames = std::atoi(argv[++i]);
        else if (a == "--shot" && i + 1 < argc) shot = argv[++i];
        else if (a == "--screen" && i + 1 < argc) screenArg = argv[++i];
        else if (a == "--pad" && i + 1 < argc) padScript = argv[++i];
        else if (argRom.empty() && !a.empty() && a[0] != '-') argRom = a;
    }

    // La ventana de autoprueba está oculta (sin foco): sin esto el mando de prueba no llega.
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, padScript.empty() ? "0" : "1");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "No se pudo iniciar SDL", SDL_GetError(), nullptr);
        return 1;
    }

    // Bloque interno: App (Input, AudioOut, Video) debe destruirse antes de SDL_Quit.
    int exitCode = 0;
    {
        App app;
        app.base = SDL_GetBasePath();   // ya termina en separador
        if (!app.config.load(app.base + "config.ini")) app.config.save(app.base + "config.ini");

        const double pixel = app.config.aspect == 0 ? 8.0 / 7.0 : app.config.aspect == 1 ? 1.25 : 1.0;  // ancho
        const int width = static_cast<int>(256 * app.config.windowScale * pixel);
        const int height = 240 * app.config.windowScale;
        const Uint32 flags = SDL_WINDOW_RESIZABLE
                           | (app.config.fullscreen ? SDL_WINDOW_FULLSCREEN : 0)
                           | (autotestFrames > 0 ? SDL_WINDOW_HIDDEN : 0);
        if (!SDL_CreateWindowAndRenderer("Emulador NES", width, height, flags, &app.window, &app.renderer)) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "No se pudo crear la ventana", SDL_GetError(), nullptr);
            return 1;
        }
        SDL_SetRenderVSync(app.renderer, 0);
        if (!app.video.init(app.renderer)) { /* Video no informa errores: draw lo nota */ }
        if (!ui::init(app.window, app.renderer)) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "No se pudo iniciar la interfaz", SDL_GetError(), nullptr);
            return 1;
        }
        if (!app.audio.open(app.config.audioLatencyMs, app.config.audioDevice)) { /* sigue sin sonido */ }
        app.applyVideo();
        app.applyAudio();
        app.applyRewind();
        app.library.loadData(app.base + "biblioteca.tsv");
        app.rescan();

        // Al abrir: el juego del argumento; si no, la biblioteca o el último juego según los ajustes.
        std::error_code ec;
        if (!argRom.empty()) app.openRom(argRom);
        else if (!app.config.startInLibrary && !app.config.lastRom.empty()
                 && std::filesystem::exists(toPath(app.config.lastRom), ec))
            app.openRom(app.config.lastRom);
        else {
            app.selected = app.config.lastRom;  // A vuelve a abrir el último
            app.showScreen(Screen::Games);
        }

        if (autotestFrames > 0) {
            std::vector<float> discarded;
            for (int i = 0; i < autotestFrames && app.nes.loaded(); ++i) {
                pollEvents(app);
                app.input.update();
                app.emulate(1);  // el mismo camino que al jugar: cuenta el tiempo y saca la portada
                countFps(app, 1);
                drawFrame(app);
                SDL_RenderPresent(app.renderer);
                discarded.clear();
                app.nes.audio.drain(discarded);
            }
            if (screenArg == "games") app.showGames();
            else if (screenArg == "pause") app.showScreen(Screen::PauseMenu);
            else if (screenArg == "settings") app.openSettings();
            else if (screenArg == "cheats") app.showScreen(Screen::Cheats);
            if (!padScript.empty()) playPadScript(app, padScript);
            if (!shot.empty()) {
                for (int i = 0; i < 5; ++i) {
                    pollEvents(app);
                    drawFrame(app);
                    if (i == 4) {
                        SDL_Surface* s = SDL_RenderReadPixels(app.renderer, nullptr);
                        if (s) { SDL_SavePNG(s, shot.c_str()); SDL_DestroySurface(s); }
                    }
                    SDL_RenderPresent(app.renderer);
                }
            }
            std::printf("frames=%d pads=%d rom=%s\n", autotestFrames, app.input.padCount(), app.gameName().c_str());
            std::fflush(stdout);
            exitCode = app.nes.loaded() ? 0 : 2;
            app.running = false;
        }

        const double period = 1e9 / kFrameHz;
        double next = static_cast<double>(SDL_GetTicksNS());
        while (app.running) {
            const Pace speed = pace(app);
            const double frame = period * speed.stretch;
            const double now = static_cast<double>(SDL_GetTicksNS());
            next += frame;
            if (now - next > 3 * frame) next = now;  // muy atrasado: vuelve a empezar la cuenta
            else if (next > now) SDL_DelayPrecise(static_cast<Uint64>(next - now));
            step(app, speed.frames);
            SDL_RenderPresent(app.renderer);
            app.pushAudio();
        }

        app.closeGame();
        if (autotestFrames == 0) app.config.save(app.base + "config.ini");
        ui::shutdown();
        app.video.destroy();
        SDL_DestroyRenderer(app.renderer);
        SDL_DestroyWindow(app.window);
    }
    SDL_Quit();
    return exitCode;
}
