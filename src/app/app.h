// Estado de la aplicación y acciones comunes. main.cpp tiene el ciclo principal; ui/ dibuja las pantallas.
#pragma once
#include <SDL3/SDL.h>
#include <mutex>
#include <string>
#include <vector>
#include "../core/nes.h"
#include "audio.h"
#include "cheats.h"
#include "config.h"
#include "input.h"
#include "library.h"
#include "rewind.h"
#include "video.h"

namespace nes {

// Games = la biblioteca; Slots = ranuras de estado; Resume = pregunta si continuar donde se dejó.
enum class Screen { Games, Playing, PauseMenu, Settings, Slots, Resume, Cheats };

class App {
public:
    Config config;
    Input input{config};
    AudioOut audio;
    Video video;
    Nes nes;
    Library library;               // juegos de las carpetas y sus datos (biblioteca.tsv)
    std::string selected;          // ruta marcada en la biblioteca
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    std::string base;              // carpeta del .exe, termina en separador
    std::string romPath;           // juego cargado ("" si no hay), ruta absoluta
    std::string message;           // error que muestra la biblioteca
    std::string toastText;
    Uint64 toastUntil = 0;         // en SDL_GetTicks()
    Screen screen = Screen::Games;
    bool running = true;
    bool paused = false;           // pausa con P, sin menú
    int fps = 0;                   // cuadros emulados en el último segundo (main.cpp)
    bool askExit = false;          // hay que preguntar si salir
    int slot = 1;                  // ranura de estado actual, 1..saves::kSlots
    bool slotsSaving = false;      // la pantalla Slots guarda (true) o carga (false)
    std::vector<CheatEntry> cheatList;  // trucos del juego cargado

    void toast(const std::string& text);
    std::string gameName() const;                          // juego cargado, sin extensión
    std::string savePath(const std::string& ext) const;    // base + "Partidas/" + juego + ext
    std::string coverPath(const std::string& name) const;  // base + "Portadas/" + name + ".png"
    std::string statePath(int n) const;                    // saves::slotPath del juego cargado
    std::string slotDate(int n) const;                     // "dd/mm/aaaa hh:mm"; "" si la ranura está vacía

    bool openRom(const std::string& path);   // si falla: message, pantalla Games y false
    void saveBattery();                      // solo si la SRAM cambió
    void saveProgress();                     // batería y tiempo jugado (biblioteca.tsv)
    void closeGame();                        // saveProgress y guardado automático: antes de otro juego o de salir
    void saveState();                        // ranura actual y su miniatura (statePath(slot) + ".png"), con aviso
    void loadState();                        // ranura actual; antes recuerda lo que había para undoLoad
    void changeSlot(int delta);              // circular, con aviso de la ranura
    bool canUndoLoad() const { return !undo_.empty(); }
    void undoLoad();
    void openSlots(bool saving);
    void resume(bool loadAuto);              // respuesta de la pantalla Resume; pasa a Playing
    void screenshot();                       // Capturas/<juego> <fecha y hora>.png, con aviso
    void applyVideo();                       // paleta (Paletas/config.palette) y límite de sprites a la PPU
    void applyAudio();                       // volumen por canal a la APU
    void reopenAudio();                      // vuelve a abrir la salida con config.audioDevice
    void applyRewind();                      // capacidad del rebobinado según config.rewindSeconds
    void setCheats(std::vector<CheatEntry> list);  // guarda Trucos/<juego>.txt y los aplica
    void stepFrame();                        // pausa y avanza un cuadro

    void rescan();                           // relee Roms y config.romFolders; suelta las portadas
    void showGames();                        // guarda el progreso, reescanea y muestra la biblioteca
    void toggleFavorite(const std::string& path);  // y guarda biblioteca.tsv
    void addFolderDialog();                  // diálogo de Windows; lo elegido llega con takeDialogFolders
    void takeDialogFolders();                // en cada vuelta: añade lo elegido, guarda config.ini, reescanea
    void removeFolder(std::size_t index);    // de config.romFolders; guarda config.ini y reescanea

    void showScreen(Screen s);               // cambia de pantalla y pausa o reanuda el audio
    void openSettings();                     // recuerda la pantalla a la que se vuelve
    void closeSettings();                    // vuelve y guarda config.ini
    void toggleFullscreen();
    void requestExit();                      // con config.confirmExit pregunta (askExit); si no, running = false

    void handleActions();                    // atajos y navegación: tras input.update()
    void emulate(int frames);                // manda los controles y corre 'frames' cuadros
    void pushAudio();

private:
    void saveAutoCover();                    // Portadas/<juego>.png si no existe
    bool savePng(const std::string& path) const;  // el cuadro actual; crea la carpeta
    void loadCheats();                       // al abrir un juego
    std::vector<u8> undo_;                   // estado anterior a la última carga; vacío al abrir un juego
    RewindBuffer rewind_;
    int sinceSnapshot_ = 0;                  // cuadros desde el último estado del rebobinado
    bool touched_ = false;                   // ya se continuó o se jugó bastante: el automático puede pisarse
    bool resumePending_ = false;             // showScreen(Playing) lleva a Resume hasta que se responda
    Screen settingsReturn_ = Screen::Games;
    std::vector<u8> lastSram_;               // última SRAM escrita en el .sav
    bool waitRelease_ = false;               // lo ya presionado no pasa al juego hasta soltarlo
    int frames_ = 0;
    int playFrames_ = 0;                     // cuadros jugados aún sin sumar a la biblioteca
    int coverFrames_ = 0;                    // cuadros jugados desde que se abrió el juego
    std::mutex dialogMutex_;
    std::vector<std::string> dialogFolders_; // la escribe el diálogo, quizá desde otro hilo
};

} // namespace nes
