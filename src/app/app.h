// Estado de la aplicación y acciones comunes. main.cpp tiene el ciclo principal; ui/ dibuja las pantallas.
#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include "../core/nes.h"
#include "audio.h"
#include "config.h"
#include "input.h"
#include "menu.h"
#include "video.h"

namespace nes {

enum class Screen { Games, Playing, PauseMenu, Settings };

class App {
public:
    Config config;
    Input input{config};
    AudioOut audio;
    Video video;
    Nes nes;
    RomMenu games;                 // lista de juegos
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    std::string base;              // carpeta del .exe, termina en separador
    std::string romPath;           // juego cargado ("" si no hay)
    std::string message;           // error que muestra la lista de juegos
    std::string toastText;
    Uint64 toastUntil = 0;         // en SDL_GetTicks()
    Screen screen = Screen::Games;
    bool running = true;
    bool paused = false;           // pausa con P, sin menú

    void toast(const std::string& text);
    std::string gameName() const;                        // juego cargado, sin extensión
    std::string savePath(const std::string& ext) const;  // base + "Partidas/" + juego + ext

    bool openRom(const std::string& path);   // si falla: message, pantalla Games y false
    void saveBattery();                      // solo si la SRAM cambió
    void saveState();                        // Partidas/<juego>.estado, con aviso
    void loadState();

    void showGames();                        // reescanea Roms y muestra la lista
    void showScreen(Screen s);               // cambia de pantalla y pausa o reanuda el audio
    void openSettings();                     // recuerda la pantalla a la que se vuelve
    void closeSettings();                    // vuelve y guarda config.ini
    void toggleFullscreen();

    void handleActions();                    // atajos y navegación: tras input.update()
    void emulate(int frames);                // manda los controles y corre 'frames' cuadros
    void pushAudio();

private:
    Screen settingsReturn_ = Screen::Games;
    std::vector<u8> lastSram_;               // última SRAM escrita en el .sav
    bool waitRelease_ = false;               // lo ya presionado no pasa al juego hasta soltarlo
    int frames_ = 0;
};

} // namespace nes
