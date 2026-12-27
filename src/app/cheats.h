// Trucos Game Genie de cada juego: un archivo de texto con una línea por código. No usa SDL.
#pragma once
#include <string>
#include <vector>
#include "../core/genie.h"

namespace nes {

struct CheatEntry {
    std::string code;     // 6 u 8 letras en mayúsculas
    std::string name;     // opcional; puede tener espacios
    bool enabled = true;
};

namespace cheats {

// Formato de cada línea: "1 SXIOPO Vidas infinitas" (1 activo, 0 apagado). Las líneas mal escritas
// o con un código que decodeGameGenie rechaza se saltan. Vacío si el archivo no existe.
std::vector<CheatEntry> load(const std::string& path);
bool save(const std::string& path, const std::vector<CheatEntry>& list);  // crea la carpeta; lista vacía: borra el archivo
std::vector<Cheat> active(const std::vector<CheatEntry>& list);          // los activos, ya decodificados

} // namespace cheats
} // namespace nes
