// config.ini: opciones y controles.
#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <string>
#include <vector>

namespace nes {

// Orden de los botones en los mapas de controles.
enum PadIndex { IdxA, IdxB, IdxSelect, IdxStart, IdxUp, IdxDown, IdxLeft, IdxRight, IdxTurboA, IdxTurboB, IdxCount };

struct Config {
    int windowScale = 3;          // 1-6
    bool fullscreen = false;
    bool tvAspect = true;         // píxel 8:7, como en un televisor; false = píxeles cuadrados
    bool smooth = false;          // filtro lineal
    float volume = 0.7f;          // 0-1
    int audioLatencyMs = 40;      // 20-200
    float stickDeadzone = 0.5f;   // 0.1-0.9
    std::string lastRom;
    bool pauseOnFocusLoss = true; // abre el menú de pausa si la ventana pierde el foco
    bool confirmExit = false;     // preguntar antes de salir
    bool autoSave = true;         // guardar al cerrar el juego y ofrecer continuar al abrirlo
    bool startInLibrary = true;   // al abrir: biblioteca; false = el último juego
    bool libraryGrid = true;      // biblioteca en cuadrícula o en lista
    int librarySort = 0;          // 0 nombre, 1 última vez, 2 más jugado
    std::vector<std::string> romFolders;  // carpetas de juegos además de Roms (UTF-8)

    std::array<SDL_GamepadButton, IdxCount> pad{
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START,
        SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
        SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_NORTH};
    std::array<SDL_Scancode, IdxCount> keys{
        SDL_SCANCODE_X, SDL_SCANCODE_Z, SDL_SCANCODE_RSHIFT, SDL_SCANCODE_RETURN,
        SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
        SDL_SCANCODE_S, SDL_SCANCODE_A};

    bool load(const std::string& path);        // false si no existe. Los valores inválidos se ignoran y queda el valor por defecto
    bool save(const std::string& path) const;  // escribe todas las opciones con comentarios en español
};

} // namespace nes
