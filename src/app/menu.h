// Lista de ROMs. Se maneja con el mando, el teclado o el ratón.
#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include "input.h"

namespace nes {

class RomMenu {
public:
    void scan(const std::string& folder);           // busca .nes (también en subcarpetas), ordenadas por nombre. No falla si la carpeta no existe
    // Devuelve la ruta elegida, o "" si todavía no se elige nada.
    std::string update(const Actions& actions);
    void draw(SDL_Renderer* r, const Input& input, const std::string& message) const;  // dibuja en un lienzo lógico de 512x480
    bool empty() const { return roms_.empty(); }
    void select(const std::string& path);           // deja marcada esa ROM

private:
    struct Entry { std::string path, name; };
    std::vector<Entry> roms_;
    int index_ = 0;
};

} // namespace nes
