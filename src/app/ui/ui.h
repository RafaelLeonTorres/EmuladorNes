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
void setNavigation(bool on);                            // moverse por los menús con mando y teclado
void drawToast(const std::string& text, bool top);       // aviso abajo a la izquierda, o arriba a la derecha
void drawFps(int fps);                                   // contador arriba a la izquierda

void drawPauseMenu(App& app);                           // pause.cpp
void drawExitConfirm(App& app);                         // pause.cpp: pregunta de salida si app.askExit
void drawSettings(App& app);                            // settings.cpp
void drawControlsTab(App& app);                         // controls.cpp: contenido de la pestaña Controles
void drawHotkeysTab(App& app);                          // controls.cpp: contenido de la pestaña Atajos
void drawAudioTab(App& app);                            // settings_extra.cpp: contenido de la pestaña Audio
void drawEmulationTab(App& app);                        // settings_extra.cpp: contenido de la pestaña Emulación
void drawCheats(App& app);                              // ui/cheats.cpp: pantalla Cheats
void drawLibrary(App& app);                             // library.cpp: pantalla Games
void releaseCovers();                                   // library.cpp: suelta las texturas de las portadas
void drawSlots(App& app);                               // slots.cpp: pantalla Slots
void drawResume(App& app);                              // slots.cpp: pantalla Resume
void releaseThumbnails();                               // slots.cpp: suelta las texturas de las miniaturas

} // namespace ui
} // namespace nes
