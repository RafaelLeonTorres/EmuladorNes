// Ejecuta una ROM sin pantalla.
//   headless rom.nes [opciones]
//   --frames N        cuadros a emular (por defecto 1800)
//   --blargg          termina cuando la ROM avisa su resultado en $6000 y lo muestra
//   --text            al final muestra la nametable como texto (pruebas antiguas)
//   --input "F:B:D,.."  desde el cuadro F mantiene los botones B durante D cuadros. B: A B S(elect) T(start) U D L R
//   --shot "F=ruta.ppm,.."  guarda la imagen del cuadro F
//   --wav ruta.wav    guarda el sonido
//   --statetest F     guarda en el cuadro F, sigue 120 cuadros, carga y comprueba que se repita idéntico
//   --hash            muestra una suma de la imagen final
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include "../src/core/nes.h"

using namespace nes;

static u64 hashFrame(const Nes& n) {
    u64 h = 1469598103934665603ull;
    for (int i = 0; i < kScreenW * kScreenH; i++) h = (h ^ n.framebuffer()[i]) * 1099511628211ull;
    return h;
}
static void savePpm(const Nes& n, const std::string& path) {
    std::ofstream f(path, std::ios::binary);
    f << "P6\n256 240\n255\n";
    for (int i = 0; i < kScreenW * kScreenH; i++) {
        const u32 c = n.framebuffer()[i];
        const char rgb[3] = {static_cast<char>(c >> 16), static_cast<char>(c >> 8), static_cast<char>(c)};
        f.write(rgb, 3);
    }
}
static u8 buttonOf(char c) {
    switch (c) {
        case 'A': return BtnA; case 'B': return BtnB; case 'S': return BtnSelect; case 'T': return BtnStart;
        case 'U': return BtnUp; case 'D': return BtnDown; case 'L': return BtnLeft; case 'R': return BtnRight;
        default: return 0;
    }
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    int frames = 1800, stateAt = -1;
    bool blargg = false, text = false, hash = false, noLimit = false;
    std::string wav;
    std::map<int, std::string> shots;
    struct Press { int from, until; u8 buttons; };
    std::vector<Press> presses;
    for (int i = 2; i < argc; i++) {
        const std::string o = argv[i];
        auto next = [&] { return std::string(i + 1 < argc ? argv[++i] : ""); };
        if (o == "--frames") frames = std::atoi(next().c_str());
        else if (o == "--blargg") blargg = true;
        else if (o == "--text") text = true;
        else if (o == "--hash") hash = true;
        else if (o == "--wav") wav = next();
        else if (o == "--statetest") stateAt = std::atoi(next().c_str());
        else if (o == "--nolimit") noLimit = true;
        else if (o == "--shot") { std::stringstream ss(next()); std::string p; while (std::getline(ss, p, ',')) shots[std::atoi(p.c_str())] = p.substr(p.find('=') + 1); }
        else if (o == "--input") {
            std::stringstream ss(next()); std::string p;
            while (std::getline(ss, p, ',')) {
                int f = 0, d = 0; char b[16] = {};
                if (std::sscanf(p.c_str(), "%d:%15[A-Z]:%d", &f, b, &d) == 3) { u8 m = 0; for (char* c = b; *c; c++) m |= buttonOf(*c); presses.push_back({f, f + d, m}); }
            }
        }
    }
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<u8> rom((std::istreambuf_iterator<char>(f)), {});
    Nes nes;
    std::string err;
    if (!nes.load(rom, err)) { std::printf("NO CARGA: %s\n", err.c_str()); return 3; }
    nes.ppu.spriteLimit = !noLimit;  // --nolimit: dibuja también los sprites que el chip descarta
    std::vector<float> audio;
    int resetIn = -1;
    bool asked = false;
    auto run = [&](int i) {
        u8 b = 0;
        for (const auto& p : presses) if (i >= p.from && i < p.until) b |= p.buttons;
        nes.setButtons(0, b);
        nes.runFrame();
        nes.audio.drain(audio);
    };
    const auto t0 = std::chrono::steady_clock::now();
    int i = 0;
    for (; i < frames; i++) {
        run(i);
        if (auto s = shots.find(i); s != shots.end()) savePpm(nes, s->second);
        if (i == stateAt) {
            const auto st = nes.saveState();
            std::vector<u64> a;
            for (int k = 1; k <= 120; k++) { run(i + k); a.push_back(hashFrame(nes) ^ nes.cpu.cycles); }
            if (st.empty() || !nes.loadState(st)) { std::printf("ESTADO: no carga\n"); return 1; }
            for (int k = 1; k <= 120; k++) { run(i + k); if ((hashFrame(nes) ^ nes.cpu.cycles) != a[k - 1]) { std::printf("ESTADO: difiere en el cuadro +%d\n", k); return 1; } }
            const auto before = nes.saveState();
            auto bad = st; bad.resize(bad.size() / 2);
            const bool rejected = !nes.loadState(bad) && !nes.loadState({}) && nes.saveState() == before;
            std::printf("ESTADO OK (%zu bytes, datos dañados %s)\n", st.size(), rejected ? "rechazados" : "ACEPTADOS O ALTERAN LA PARTIDA");
            return rejected ? 0 : 1;
        }
        if (blargg && nes.peek(0x6001) == 0xDE && nes.peek(0x6002) == 0xB0 && nes.peek(0x6003) == 0x61) {
            const u8 st = nes.peek(0x6000);
            // $81 = la ROM pide un reinicio. Se atiende una sola vez, 12 cuadros después.
            if (st == 0x81 && !asked) { asked = true; resetIn = 12; }
            if (st == 0x80) asked = false;
            if (resetIn >= 0 && resetIn-- == 0) nes.reset();
            if (st < 0x80) {
                std::string msg;
                for (u16 a = 0x6004; nes.peek(a) && msg.size() < 1500; a++) msg += static_cast<char>(nes.peek(a));
                while (!msg.empty() && msg.back() == '\n') msg.pop_back();
                std::printf("%s (codigo %d)\n%s\n", st == 0 ? "PASA" : "FALLA", st, msg.c_str());
                return st;
            }
        }
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (blargg) std::printf("SIN RESULTADO en %d cuadros (pc=%04X jam=%d $6000=%02X)\n", frames, nes.cpu.pc, nes.cpu.jammed, nes.peek(0x6000));
    if (hash) std::printf("hash %016llx  %.0f cuadros/s  audio %zu muestras\n", static_cast<unsigned long long>(hashFrame(nes)), frames / secs, audio.size());
    if (!wav.empty()) {
        std::ofstream w(wav, std::ios::binary);
        auto u32le = [&](u32 v) { w.write(reinterpret_cast<const char*>(&v), 4); };
        auto u16le = [&](u16 v) { w.write(reinterpret_cast<const char*>(&v), 2); };
        const u32 bytes = static_cast<u32>(audio.size() * 2);
        w << "RIFF"; u32le(36 + bytes); w << "WAVEfmt "; u32le(16); u16le(1); u16le(1); u32le(48000); u32le(96000); u16le(2); u16le(16); w << "data"; u32le(bytes);
        for (float s : audio) u16le(static_cast<u16>(static_cast<i16>((s < -1 ? -1 : s > 1 ? 1 : s) * 32000)));
    }
    if (text) {
        // Dos lecturas seguidas de $2007 cuentan como una en el chip: hay que avanzar la PPU entre ellas.
        auto vram = [&] { for (int k = 0; k < 12; k++) nes.ppu.tick(); return nes.ppu.readRegister(0x2007); };
        nes.ppu.writeRegister(0x2001, 0);
        nes.ppu.tick();
        (void)nes.ppu.readRegister(0x2002);
        nes.ppu.writeRegister(0x2000, 0);
        nes.ppu.writeRegister(0x2006, 0x20);
        nes.ppu.writeRegister(0x2006, 0x00);
        (void)vram();
        for (int r = 0; r < 30; r++) {
            std::string l;
            for (int c = 0; c < 32; c++) { const u8 t = vram(); l += t >= 32 && t < 127 ? static_cast<char>(t) : ' '; }
            while (!l.empty() && l.back() == ' ') l.pop_back();
            if (!l.empty()) std::printf("| %s\n", l.c_str());
        }
    }
    return blargg ? 4 : 0;
}
