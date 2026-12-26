// ROMs dañadas al azar: ninguna debe leer fuera de memoria ni colgar el programa. Se compila con -fsanitize=address,undefined.
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include "../src/core/nes.h"
using namespace nes;
int main(int argc, char** argv) {
    std::mt19937 rng(1234);
    int loaded = 0, rejected = 0;
    const int rounds = argc > 1 ? std::atoi(argv[1]) : 300;
    static const u8 mappers[] = {0, 1, 2, 3, 4, 7, 11, 66};
    for (int i = 0; i < rounds; i++) {
        const int prg = 1 + static_cast<int>(rng() % 4), chr = static_cast<int>(rng() % 3), m = mappers[rng() % 8];
        std::vector<u8> d(16 + static_cast<std::size_t>(prg) * 16384 + static_cast<std::size_t>(chr) * 8192);
        for (u8& b : d) b = static_cast<u8>(rng());
        const u8 h[16] = {'N', 'E', 'S', 0x1A, static_cast<u8>(prg), static_cast<u8>(chr), static_cast<u8>((m << 4) | (rng() & 0xB)), static_cast<u8>(m & 0xF0)};
        std::copy(h, h + 16, d.begin());
        if (i % 3 == 0) for (int k = 4; k < 16; k++) if (rng() % 3 == 0) d[k] = static_cast<u8>(rng());
        if (i % 5 == 0) d.resize(rng() % d.size());
        Nes n; std::string e;
        if (!n.load(d, e)) { rejected++; if (e.empty()) { std::printf("sin mensaje de error\n"); return 1; } continue; }
        loaded++;
        std::vector<float> a;
        for (int f = 0; f < 12; f++) { n.setButtons(0, static_cast<u8>(rng())); n.runFrame(); n.audio.drain(a); }
        auto st = n.saveState();
        for (int k = 0; k < 20; k++) st[12 + rng() % (st.size() - 12)] = static_cast<u8>(rng());  // estado alterado
        if (n.loadState(st)) for (int f = 0; f < 6; f++) { n.runFrame(); n.audio.drain(a); }
        if (i % 40 == 0) n.reset();
    }
    std::printf("fuzz OK: %d cargadas, %d rechazadas\n", loaded, rejected);
}
