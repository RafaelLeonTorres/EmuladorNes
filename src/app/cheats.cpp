// Guardar y leer los trucos de un juego.
#include "cheats.h"
#include "files.h"

#include <filesystem>
#include <sstream>
#include <system_error>

namespace nes::cheats {

std::vector<CheatEntry> load(const std::string& path) {
    const std::vector<u8> bytes = readFile(path, 65536);
    std::istringstream in(std::string(bytes.begin(), bytes.end()));
    std::vector<CheatEntry> list;
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream parts(line);
        std::string flag, code, name;
        if (!(parts >> flag >> code) || (flag != "0" && flag != "1")) continue;
        std::getline(parts >> std::ws, name);
        for (char& c : code)
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        Cheat decoded;
        if (decodeGameGenie(code, decoded)) list.push_back({code, name, flag == "1"});
    }
    return list;
}

bool save(const std::string& path, const std::vector<CheatEntry>& list) {
    if (list.empty()) {
        std::error_code ec;
        std::filesystem::remove(toPath(path), ec);
        return !ec;
    }
    std::string text;
    for (const CheatEntry& e : list)
        text += std::string(e.enabled ? "1 " : "0 ") + e.code + (e.name.empty() ? "" : " " + e.name) + "\n";
    return writeFileSafe(path, std::vector<u8>(text.begin(), text.end()));
}

std::vector<Cheat> active(const std::vector<CheatEntry>& list) {
    std::vector<Cheat> out;
    for (const CheatEntry& e : list) {
        Cheat c;
        if (e.enabled && decodeGameGenie(e.code, c)) out.push_back(c);
    }
    return out;
}

} // namespace nes::cheats
