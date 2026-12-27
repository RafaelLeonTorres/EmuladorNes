// Decodificación de códigos Game Genie (tabla de bits de nesdev).
#include "genie.h"

namespace nes {

bool decodeGameGenie(std::string_view code, Cheat& out) {
    constexpr std::string_view kLetters = "APZLGITYEOXUKSVN";  // cada letra vale su posición
    if (code.size() != 6 && code.size() != 8) return false;
    int n[8] = {};
    for (std::size_t i = 0; i < code.size(); ++i) {
        const char c = code[i] >= 'a' && code[i] <= 'z' ? static_cast<char>(code[i] - 'a' + 'A') : code[i];
        const std::size_t v = kLetters.find(c);
        if (v == std::string_view::npos) return false;
        n[i] = static_cast<int>(v);
    }
    out.addr = static_cast<u16>(0x8000 + (((n[3] & 7) << 12) | ((n[5] & 7) << 8) | ((n[4] & 8) << 8)
                                          | ((n[2] & 7) << 4) | ((n[1] & 8) << 4) | (n[4] & 7) | (n[3] & 8)));
    const int data = ((n[1] & 7) << 4) | ((n[0] & 8) << 4) | (n[0] & 7);
    if (code.size() == 6) {
        out.data = static_cast<u8>(data | (n[5] & 8));
        out.compare = -1;
    } else {
        out.data = static_cast<u8>(data | (n[7] & 8));
        out.compare = ((n[7] & 7) << 4) | ((n[6] & 8) << 4) | (n[6] & 7) | (n[5] & 8);
    }
    return true;
}

} // namespace nes
