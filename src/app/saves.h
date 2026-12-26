// Archivos de partidas: ranuras de estado, guardado automático y cuándo continuar. No usa SDL.
#pragma once
#include <string>

namespace nes::saves {

inline constexpr int kSlots = 10;

// folder termina en separador (base + "Partidas/"). La ranura 1 es el .estado de siempre.
std::string slotPath(const std::string& folder, const std::string& game, int slot);
std::string autoPath(const std::string& folder, const std::string& game);
// La ranura guardada más recientemente; 1 si no hay ninguna.
int latestSlot(const std::string& folder, const std::string& game);
// true si hay guardado automático y el .sav no es más nuevo. Si lo fuera, cargarlo desharía
// lo que se guardó dentro del juego y el siguiente .sav lo perdería.
bool canResume(const std::string& autoFile, const std::string& savFile);

} // namespace nes::saves
