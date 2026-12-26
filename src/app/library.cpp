// Biblioteca de juegos: escaneo de carpetas y datos en biblioteca.tsv. Sin SDL.
#include "library.h"
#include "files.h"
#include "../core/mapper.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace nes {

namespace {

std::string lower(const std::string& s) {
    std::string r = s;
    for (char& c : r) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return r;
}

bool hasNesExt(const std::filesystem::path& p) {
    return lower(p.extension().string()) == ".nes";
}

// true si 's' entera es un número y queda en 'out'.
bool readInt(const std::string& s, std::int64_t& out) {
    if (s.empty()) return false;
    const char* first = s.data();
    const char* last = first + s.size();
    const auto res = std::from_chars(first, last, out);
    return res.ec == std::errc{} && res.ptr == last;
}

} // namespace

void Library::scan(const std::vector<std::string>& folders) {
    games_.clear();
    for (const std::string& f : folders) {
        const std::filesystem::path dir = toPath(f);
        std::error_code ec;
        if (!std::filesystem::is_directory(dir, ec)) continue;

        std::filesystem::recursive_directory_iterator it(
            dir, std::filesystem::directory_options::skip_permission_denied, ec);
        const std::filesystem::recursive_directory_iterator end;
        for (; it != end; it.increment(ec)) {
            if (ec) break;  // fallo de lectura: se deja la carpeta como vaya
            ec.clear();     // el siguiente is_regular_file / file_size parte limpio
            const std::filesystem::directory_entry& entry = *it;
            if (!entry.is_regular_file(ec)) continue;
            if (!hasNesExt(entry.path())) continue;

            GameEntry game;
            game.path = toUtf8(entry.path());
            game.name = toUtf8(entry.path().stem());
            bool repeated = false;
            for (const GameEntry& g : games_) {
                if (g.path == game.path) { repeated = true; break; }
            }
            if (repeated) continue;

            // Solo la cabecera: 16 bytes bastan para parsear.
            std::ifstream in(entry.path(), std::ios::binary);
            u8 header[16] = {};
            std::size_t got = 0;
            if (in) {
                in.read(reinterpret_cast<char*>(header), 16);
                got = static_cast<std::size_t>(in.gcount());
            }

            RomHeader h;
            std::string error;
            if (!parseRomHeader(header, got, h, error)) {
                game.mapper = -1;
                game.problem = error;
            } else {
                game.mapper = h.mapper;
                game.sizeKb = static_cast<u32>((h.prgBytes + h.chrBytes) / 1024);
                const std::uintmax_t fileSize = std::filesystem::file_size(entry.path(), ec);
                const std::uintmax_t needed =
                    16 + (h.trainer ? 512 : 0) + h.prgBytes + h.chrBytes;
                if (!mapperSupported(h.mapper)) {
                    game.problem = "Mapper " + std::to_string(h.mapper) + " no compatible todavía";
                } else if (ec || fileSize < needed) {
                    game.problem = "Archivo incompleto";
                }
            }
            apply(game);
            games_.push_back(std::move(game));
        }
    }

    std::sort(games_.begin(), games_.end(), [](const GameEntry& a, const GameEntry& b) {
        const std::string la = lower(a.name);
        const std::string lb = lower(b.name);
        if (la != lb) return la < lb;
        return a.path < b.path;
    });
}

void Library::apply(GameEntry& game) const {
    const auto it = data_.find(game.path);
    if (it == data_.end()) return;
    game.favorite = it->second.favorite;
    game.lastPlayed = it->second.lastPlayed;
    game.playSeconds = it->second.playSeconds;
}

void Library::loadData(const std::string& file) {
    data_.clear();
    std::ifstream in(toPath(file));
    if (!in) return;

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;

        // Formato: favorito(0/1) \t lastPlayed \t playSeconds \t ruta
        // La ruta es el último campo: tres tabuladores y el resto de la línea.
        std::size_t pos = 0;
        std::int64_t fav = 0, lastPlayed = 0, playSeconds = 0;
        bool ok = true;
        for (std::int64_t* field : {&fav, &lastPlayed, &playSeconds}) {
            const std::size_t tab = line.find('\t', pos);
            if (tab == std::string::npos || !readInt(line.substr(pos, tab - pos), *field)) {
                ok = false;
                break;
            }
            pos = tab + 1;
        }
        if (!ok || pos >= line.size()) continue;  // línea mal formada: se salta

        Data d;
        d.favorite = fav != 0;
        d.lastPlayed = lastPlayed;
        d.playSeconds = playSeconds;
        data_[line.substr(pos)] = d;
    }

    for (GameEntry& game : games_) apply(game);
}

bool Library::saveData(const std::string& file) const {
    std::string out = "# biblioteca\n";
    for (const auto& [path, d] : data_) {
        out += (d.favorite ? '1' : '0');
        out += '\t';
        out += std::to_string(d.lastPlayed);
        out += '\t';
        out += std::to_string(d.playSeconds);
        out += '\t';
        out += path;
        out += '\n';
    }
    return writeFileSafe(file, std::vector<u8>(out.begin(), out.end()));
}

void Library::toggleFavorite(const std::string& path) {
    Data& d = data_[path];
    d.favorite = !d.favorite;
    for (GameEntry& game : games_) {
        if (game.path == path) apply(game);
    }
}

void Library::recordPlay(const std::string& path, std::int64_t now, std::int64_t seconds) {
    Data& d = data_[path];
    d.lastPlayed = now;
    d.playSeconds += seconds;
    for (GameEntry& game : games_) {
        if (game.path == path) apply(game);
    }
}

} // namespace nes
