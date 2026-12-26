// Interfaz con Dear ImGui: menú de pausa, ajustes y avisos.
#pragma once
#include <SDL3/SDL.h>
#include <string>

namespace nes {

class App;

namespace ui {

bool init(SDL_Window* window, SDL_Renderer* renderer);  // contexto, estilo, fuente Segoe UI, mando y teclado
void shutdown();
void processEvent(const SDL_Event& e);
void begin();                                           // empieza el cuadro de ImGui
void end(SDL_Renderer* renderer);                       // dibuja la interfaz encima de lo ya dibujado
bool capturesBack();                                    // desplegable abierto o control en edición: B/Esc es de ImGui
void drawToast(const std::string& text);                // aviso abajo a la izquierda

void drawPauseMenu(App& app);                           // pause.cpp
void drawSettings(App& app);                            // settings.cpp

} // namespace ui
} // namespace nes
