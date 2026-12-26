// Biblioteca de juegos: carpetas escaneadas y datos de cada juego. No usa SDL (se prueba sin ventana).
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "../core/common.h"

namespace nes {

struct GameEntry {
    std::string path;               // UTF-8
    std::string name;               // nombre del archivo sin extensión
    std::string problem;            // "" si se puede jugar; si no, el motivo
    int mapper = -1;                // -1: la cabecera no es válida
    u32 sizeKb = 0;                 // PRG + CHR
    bool favorite = false;
    std::int64_t lastPlayed = 0;    // segundos desde 1970; 0: nunca
    std::int64_t playSeconds = 0;
};

class Library {
public:
    void loadData(const std::string& file);         // biblioteca.tsv; si no existe, nada
    bool saveData(const std::string& file) const;
    // Busca .nes (también en subcarpetas), sin repetidos, ordenados por nombre. No falla si falta una carpeta.
    void scan(const std::vector<std::string>& folders);
    const std::vector<GameEntry>& games() const { return games_; }
    void toggleFavorite(const std::string& path);
    void recordPlay(const std::string& path, std::int64_t now, std::int64_t seconds);  // última vez = now; suma tiempo

private:
    struct Data {
        bool favorite = false;
        std::int64_t lastPlayed = 0;
        std::int64_t playSeconds = 0;
    };
    void apply(GameEntry& game) const;   // copia data_[game.path] a la entrada
    std::vector<GameEntry> games_;
    std::map<std::string, Data> data_;   // por ruta; se conserva aunque el juego no esté ahora
};

} // namespace nes
