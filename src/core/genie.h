// Códigos Game Genie de NES: 6 letras (dirección y dato) u 8 (además, el byte que debe haber).
#pragma once
#include <string_view>
#include <vector>
#include "common.h"

namespace nes {

struct Cheat {
    u16 addr = 0x8000;
    u8 data = 0;
    int compare = -1;  // -1 = siempre; si no, solo cuando el cartucho devuelve este byte
};

// Letras APZLGITYEOXUKSVN, sin distinguir mayúsculas. false si no es un código.
bool decodeGameGenie(std::string_view code, Cheat& out);

inline u8 applyCheats(const std::vector<Cheat>& cheats, u16 addr, u8 value) {
    for (const Cheat& c : cheats)
        if (c.addr == addr && (c.compare < 0 || c.compare == value)) return c.data;
    return value;
}

} // namespace nes
