// config.ini: opciones y controles.
#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <iosfwd>
#include <string>
#include <vector>
#include "../core/common.h"

namespace nes {

// Orden de los botones en los mapas de controles.
enum PadIndex { IdxA, IdxB, IdxSelect, IdxStart, IdxUp, IdxDown, IdxLeft, IdxRight, IdxTurboA, IdxTurboB, IdxCount };

// Atajos, en este orden en hotKeys y hotPad.
enum HotIndex { HotMenu, HotSave, HotLoad, HotPrevSlot, HotNextSlot, HotPause, HotReset, HotFast, HotShot, HotFullscreen,
                HotRewind, HotSlow, HotFrame, HotCount };

// Un atajo de mando es una combinación: un bit por SDL_GamepadButton, más estos dos para los gatillos.
constexpr u32 kPadLT = 1u << 30, kPadRT = 1u << 31;
constexpr u32 padBit(SDL_GamepadButton b) { return 1u << static_cast<int>(b); }

struct Config {
    int windowScale = 3;          // 1-6
    bool fullscreen = false;
    int scaleMode = 0;            // 0 ajustar a la ventana, 1 múltiplo entero, 2 estirar
    int aspect = 0;               // píxel: 0 televisor (8:7), 1 pantalla 4:3, 2 cuadrado
    int overscan = 0;             // recorte: 0 ninguno, 1 arriba y abajo, 2 los cuatro lados (8 px)
    int filter = 0;               // 0 píxel exacto, 1 nítido suave, 2 lineal
    int upscale = 1;              // 1 ninguno, 2 Scale2x, 3 Scale3x
    bool scanlines = false;       // líneas de televisor
    bool crtMask = false;         // rejilla de colores de un CRT
    std::string palette;          // archivo .pal de Paletas/; "" = integrada
    bool spriteLimit = true;      // el límite real de 8 sprites por línea
    bool showFps = false;
    float volume = 0.7f;          // 0-1
    int audioLatencyMs = 40;      // 20-200
    float stickDeadzone = 0.5f;   // 0.1-0.9
    bool mute = false;
    std::string audioDevice;      // nombre del dispositivo de salida; "" = el predeterminado
    std::array<int, 5> channelVolume{100, 100, 100, 100, 100};  // %: pulso 1, pulso 2, triángulo, ruido, DMC
    int fastSpeed = 4;            // avance rápido: 2, 3, 4, 6 u 8 veces
    int slowPercent = 50;         // cámara lenta: 25, 50 o 75 %
    int rewindSeconds = 30;       // rebobinado: 0 (desactivado), 15, 30, 60 o 120
    int runAhead = 0;             // cuadros adelantados para quitar retardo: 0, 1 o 2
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
    std::array<SDL_Scancode, IdxCount> keys2{};  // teclado del jugador 2: sin asignar
    bool swapPads = false;        // el primer mando es del jugador 2 y el segundo del 1
    int turboHz = 15;             // pulsaciones por segundo de los turbos: 10, 15, 20 o 30
    bool allowOpposite = false;   // dejar pasar arriba+abajo o izquierda+derecha a la vez
    std::array<SDL_Scancode, HotCount> hotKeys{
        SDL_SCANCODE_ESCAPE, SDL_SCANCODE_F5, SDL_SCANCODE_F8, SDL_SCANCODE_F6, SDL_SCANCODE_F7,
        SDL_SCANCODE_P, SDL_SCANCODE_F2, SDL_SCANCODE_TAB, SDL_SCANCODE_F12, SDL_SCANCODE_F11,
        SDL_SCANCODE_R, SDL_SCANCODE_Q, SDL_SCANCODE_F};
    std::array<u32, HotCount> hotPad{   // 0 = sin asignar
        padBit(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) | padBit(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER),
        kPadLT | padBit(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER),
        kPadLT | padBit(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER),
        0, 0, 0, 0, kPadRT, 0, 0,
        kPadLT | kPadRT, 0, 0};

    bool load(const std::string& path);        // false si no existe. Los valores inválidos se ignoran y queda el valor por defecto
    bool save(const std::string& path) const;  // escribe todas las opciones con comentarios en español

private:
    // config_controls.cpp: secciones de mando, teclado y atajos.
    void loadControl(const std::string& section, const std::string& key, const std::string& value);
    void saveControls(std::ostream& out) const;
};

} // namespace nes
