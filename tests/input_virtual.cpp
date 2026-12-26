// Prueba la entrada con mandos Xbox virtuales de SDL: botones por defecto, palanca, turbo, combinaciones y conexión en caliente.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstdio>
#include "../src/app/input.h"
#include "../src/core/nes.h"

using namespace nes;
static int failures = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "PASA " : "FALLA", what); failures += !ok; }

static SDL_JoystickID attach(const char* name) {
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD; d.vendor_id = 0x045E; d.product_id = 0x0B12;  // Xbox Series X|S
    d.naxes = SDL_GAMEPAD_AXIS_COUNT; d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT; d.name = name;
    return SDL_AttachVirtualJoystick(&d);
}

int main(int, char**) {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");  // la ventana de prueba no tiene foco
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::printf("SDL: %s\n", SDL_GetError()); return 2; }
    SDL_CreateWindow("prueba", 64, 64, SDL_WINDOW_HIDDEN);
    Config cfg;
    {
        Input in(cfg);
        auto pump = [&] { SDL_Event e; SDL_PumpEvents(); while (SDL_PollEvent(&e)) in.handleEvent(e); in.update(); };
        pump();
        check(in.padCount() == 0 && in.buttons(0) == 0, "sin mandos no hay botones");
        const SDL_JoystickID id1 = attach("Xbox Series X Controller"); pump();
        check(in.padCount() == 1, "detecta el mando conectado en caliente");
        SDL_Joystick* j = SDL_OpenJoystick(id1);
        for (int a = 0; a < SDL_GAMEPAD_AXIS_COUNT; a++) SDL_SetJoystickVirtualAxis(j, a, a >= SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? -32768 : 0);
        pump(); pump();
        auto press = [&](int b, bool down) { SDL_SetJoystickVirtualButton(j, b, down); };
        struct { int b; u8 want; const char* n; } map[] = {
            {SDL_GAMEPAD_BUTTON_SOUTH, BtnA, "A de Xbox -> A"}, {SDL_GAMEPAD_BUTTON_WEST, BtnB, "X de Xbox -> B"},
            {SDL_GAMEPAD_BUTTON_BACK, BtnSelect, "Vista -> Select"}, {SDL_GAMEPAD_BUTTON_START, BtnStart, "Menu -> Start"},
            {SDL_GAMEPAD_BUTTON_DPAD_UP, BtnUp, "cruceta arriba"}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, BtnDown, "cruceta abajo"},
            {SDL_GAMEPAD_BUTTON_DPAD_LEFT, BtnLeft, "cruceta izquierda"}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, BtnRight, "cruceta derecha"}};
        for (auto& m : map) { press(m.b, true); pump(); const u8 got = in.buttons(0); press(m.b, false); pump(); check(got == m.want && in.buttons(0) == 0, m.n); }
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, 32767); pump(); check(in.buttons(0) == BtnRight, "palanca a la derecha");
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, 8000); pump(); check(in.buttons(0) == 0, "zona muerta");
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, 0); SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTY, -32768); pump(); check(in.buttons(0) == BtnUp, "palanca arriba");
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTY, 0);
        press(SDL_GAMEPAD_BUTTON_EAST, true); int on = 0; for (int i = 0; i < 40; i++) { pump(); on += in.buttons(0) == BtnA; } press(SDL_GAMEPAD_BUTTON_EAST, false); pump();
        check(on == 20, "turbo A: activo la mitad de los cuadros");
        press(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true); pump(); check(!in.actions().menu, "LB solo no abre el menu");
        press(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true); pump(); check(in.actions().menu, "LB+RB abre el menu"); pump(); check(!in.actions().menu, "solo una vez");
        press(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false); press(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, false); pump();
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767); pump(); press(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true); pump();
        check(in.actions().saveState && !in.actions().loadState && !in.actions().menu, "LT+RB guarda estado"); press(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, false); pump();
        press(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true); pump(); check(in.actions().loadState && !in.actions().saveState, "LT+LB carga estado"); press(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768); SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767); pump(); check(in.fastForward(), "RT: avance rapido");
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768); pump(); check(!in.fastForward(), "RT suelto");
        press(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true); pump(); check(in.actions().down && !in.actions().up, "menu: cruceta abajo solo baja"); pump(); check(!in.actions().down, "menu: no repite enseguida");
        SDL_Delay(450); pump(); check(in.actions().down && !in.actions().up, "menu: se repite al mantener"); press(SDL_GAMEPAD_BUTTON_DPAD_DOWN, false); pump();
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTY, -32768); pump(); check(in.actions().up && !in.actions().down, "menu: palanca arriba solo sube"); SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTY, 0); pump();
        press(SDL_GAMEPAD_BUTTON_DPAD_LEFT, true); pump(); check(!in.actions().up && !in.actions().down, "menu: izquierda no mueve la lista"); press(SDL_GAMEPAD_BUTTON_DPAD_LEFT, false); pump();
        press(SDL_GAMEPAD_BUTTON_SOUTH, true); pump(); check(in.actions().accept, "menu: A acepta"); press(SDL_GAMEPAD_BUTTON_SOUTH, false); pump();
        press(SDL_GAMEPAD_BUTTON_EAST, true); pump(); check(in.actions().back, "menu: B vuelve"); press(SDL_GAMEPAD_BUTTON_EAST, false); pump();
        const SDL_JoystickID id2 = attach("Xbox One Controller"); pump(); check(in.padCount() == 2, "segundo mando");
        SDL_Joystick* j2 = SDL_OpenJoystick(id2); SDL_SetJoystickVirtualButton(j2, SDL_GAMEPAD_BUTTON_SOUTH, true); pump();
        check(in.buttons(1) == BtnA && in.buttons(0) == 0, "el segundo mando es el jugador 2");
        SDL_CloseJoystick(j); SDL_DetachVirtualJoystick(id1); pump(); check(in.padCount() == 1 && in.buttons(0) == BtnA, "al desconectar el primero, el segundo pasa a jugador 1");
        SDL_CloseJoystick(j2); SDL_DetachVirtualJoystick(id2); pump(); check(in.padCount() == 0 && in.buttons(0) == 0, "sin mandos otra vez");
    }
    SDL_Quit();
    std::printf("%s\n", failures ? "HAY FALLAS" : "ENTRADA OK");
    return failures;
}
