<!-- pensar: 0 -->
# Encargo: terminar `src/app/main.cpp`

Lee solo `src/app/main.cpp`. La mayor parte está bien, pero usa funciones que no existen en SDL 3 (`SDL_Font`, `SDL_GetTextSize`, `SDL_RenderText`, `SDL_SetTextColor`, `SDL_FontDescription`), tiene marcadores y le falta el ciclo principal. Corrige con Edit. Copia el código tal cual. No busques nada más ni toques otros archivos.

1. En `App`: agrega `std::string toastText;`. `toast()` guarda en `toastText`, no en `menuMessage`. Borra `fontDescUnused_`.
2. Reemplaza `drawOverlay` y la firma de `drawGame` (ahora sin parámetros):
```cpp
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
```
3. Al final de `drawGame()`: `if (paused) drawOverlay("Pausa  (P para seguir)"); else if (!toastText.empty() && SDL_GetTicks() < toastUntil) drawOverlay(toastText);`
4. `openRom`: en la rama de error, el juego anterior (si lo hay) sigue cargado: agrega `audio.setPaused(true); menuJustOpened = true;`.
5. `main` debe estar FUERA de todo namespace: cierra `} // namespace` (el anónimo) y `} // namespace nes` antes de `int main`, y pon `using namespace nes;` justo antes. Agrega `#include <cstdlib>`.
6. Borra las líneas `SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy")` y `(void)0;`. Si falla la ventana, antes de `return 1` no llames a `SDL_Quit`.
7. Reemplaza todo desde `if (autotestFrames > 0) {` hasta el final de `main` por:
```cpp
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
```
8. En `updateMenu`, después de `openRom(r)` no hagas `return` si `inMenu` sigue activo: el menú se debe dibujar siempre.
