// Pruebas de los datos de la aplicación, sin ventana. Devuelve 0 si todo pasa.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include "../src/app/config.h"
#include "../src/app/files.h"
#include "../src/app/library.h"
#include "../src/app/saves.h"
#include "../src/app/scaling.h"
#include "../src/core/mapper.h"
#include "../src/core/ppu.h"

using namespace nes;
namespace fs = std::filesystem;

static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FALLA en la linea %d: %s\n", __LINE__, #x); ++fails; } } while (0)

static std::vector<u8> fakeRom(int mapper, int prgBanks, int chrBanks, bool battery, std::size_t cut = 0) {
    std::vector<u8> r(16 + static_cast<std::size_t>(prgBanks) * 16384 + static_cast<std::size_t>(chrBanks) * 8192, 0);
    r[0] = 'N'; r[1] = 'E'; r[2] = 'S'; r[3] = 0x1A;
    r[4] = static_cast<u8>(prgBanks);
    r[5] = static_cast<u8>(chrBanks);
    r[6] = static_cast<u8>(((mapper & 15) << 4) | (battery ? 2 : 0));
    r[7] = static_cast<u8>(mapper & 0xF0);
    if (cut) r.resize(cut);
    return r;
}

static void testHeader() {
    RomHeader h;
    std::string err;
    const auto r = fakeRom(4, 32, 0, true);
    CHECK(parseRomHeader(r.data(), r.size(), h, err));
    CHECK(h.mapper == 4 && h.prgBytes == 32u * 16384u && h.chrBytes == 0 && h.battery);
    const std::vector<u8> bad(16, 0);
    CHECK(!parseRomHeader(bad.data(), bad.size(), h, err) && !err.empty());
    auto shortTrainer = fakeRom(0, 1, 0, false, 100);  // dice tener trainer y no llega ni a él
    shortTrainer[6] |= 4;
    CHECK(!loadCartridge(shortTrainer, err) && !err.empty());
    CHECK(mapperSupported(0) && mapperSupported(4) && mapperSupported(66));
    CHECK(!mapperSupported(250));
}

static void testLibrary() {
    const fs::path dir = fs::temp_directory_path() / "nesemu_prueba_biblioteca";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir / "sub", ec);
    auto put = [](const fs::path& p, const std::vector<u8>& b) {
        std::ofstream f(p, std::ios::binary);
        f.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()));
    };
    put(dir / "b_juego.nes", fakeRom(0, 1, 1, false));
    put(dir / "sub" / "A_otro.NES", fakeRom(250, 2, 1, false));
    put(dir / "corto.nes", fakeRom(0, 2, 1, false, 100));
    put(dir / "no.txt", {1, 2, 3});

    Library lib;
    const std::string folder = toUtf8(dir);
    lib.scan({folder, folder});  // carpeta repetida: sin duplicados
    const auto& g = lib.games();
    CHECK(g.size() == 3);
    if (g.size() != 3) return;
    CHECK(g[0].name == "A_otro" && g[0].mapper == 250 && !g[0].problem.empty());
    CHECK(g[1].name == "b_juego" && g[1].problem.empty() && g[1].sizeKb == 24);
    CHECK(g[2].name == "corto" && !g[2].problem.empty());

    const std::string path = g[1].path;
    lib.toggleFavorite(path);
    lib.recordPlay(path, 1000, 90);
    lib.recordPlay(path, 2000, 30);
    const std::string data = toUtf8(dir / "biblioteca.tsv");
    CHECK(lib.saveData(data));

    Library other;
    other.loadData(data);
    other.scan({folder});
    bool found = false;
    for (const auto& e : other.games())
        if (e.path == path) {
            found = true;
            CHECK(e.favorite && e.lastPlayed == 2000 && e.playSeconds == 120);
        }
    CHECK(found);
    fs::remove_all(dir, ec);
}

static void testConfig() {
    const fs::path file = fs::temp_directory_path() / "nesemu_prueba_config.ini";
    Config c;
    c.confirmExit = true;
    c.autoSave = false;
    c.startInLibrary = false;
    c.libraryGrid = false;
    c.librarySort = 2;
    c.romFolders = {"D:\\Juegos; NES", "E:\\#1 = mejores"};  // signos que el .ini usa para otras cosas
    CHECK(c.save(toUtf8(file)));
    Config r;
    CHECK(r.load(toUtf8(file)));
    CHECK(r.confirmExit && !r.startInLibrary && !r.libraryGrid && r.librarySort == 2);
    CHECK(r.romFolders == c.romFolders);
    CHECK(!r.autoSave);
    std::ofstream(file, std::ios::binary) << "\xEF\xBB\xBF[general]\nconfirmar_salida = si\n";  // con BOM
    Config b;
    CHECK(b.load(toUtf8(file)) && b.confirmExit);

    Config v;  // todo lo de video, en valores distintos de los de fábrica
    v.scaleMode = 1;
    v.aspect = 1;
    v.overscan = 2;
    v.filter = 1;
    v.upscale = 3;
    v.scanlines = v.crtMask = v.showFps = true;
    v.spriteLimit = false;
    v.palette = "Mi paleta.pal";
    CHECK(v.save(toUtf8(file)));
    Config w;
    CHECK(w.load(toUtf8(file)));
    CHECK(w.scaleMode == 1 && w.aspect == 1 && w.overscan == 2 && w.filter == 1 && w.upscale == 3);
    CHECK(w.scanlines && w.crtMask && w.showFps && !w.spriteLimit && w.palette == v.palette);
    std::ofstream(file, std::ios::binary) << "[video]\naspecto_tv = no\nsuavizado = si\n";  // claves antiguas
    Config old;
    CHECK(old.load(toUtf8(file)) && old.aspect == 2 && old.filter == 2);
    std::error_code ec;
    fs::remove(file, ec);
}

static void testSaves() {
    const fs::path dir = fs::temp_directory_path() / "nesemu_prueba_partidas";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const std::string folder = toUtf8(dir) + "/";
    CHECK(saves::slotPath(folder, "J", 1) == folder + "J.estado");  // la de siempre
    CHECK(saves::slotPath(folder, "J", 10) == folder + "J.estado10");
    CHECK(saves::latestSlot(folder, "J") == 1);

    const auto base = fs::file_time_type::clock::now();
    auto put = [&](const std::string& path, int seconds) {
        std::ofstream(toPath(path), std::ios::binary) << 'x';
        fs::last_write_time(toPath(path), base + std::chrono::seconds(seconds), ec);
    };
    put(saves::slotPath(folder, "J", 3), 20);
    put(saves::slotPath(folder, "J", 7), 10);
    CHECK(saves::latestSlot(folder, "J") == 3);

    const std::string autoFile = saves::autoPath(folder, "J"), sav = folder + "J.sav";
    CHECK(!saves::canResume(autoFile, sav));  // no hay automático
    put(autoFile, 100);
    CHECK(saves::canResume(autoFile, sav));   // juego sin batería
    put(sav, 50);
    CHECK(saves::canResume(autoFile, sav));   // automático posterior al .sav
    put(sav, 200);
    CHECK(!saves::canResume(autoFile, sav));  // se guardó en el juego después: no pisarlo
    fs::remove_all(dir, ec);
}

// Cartucho sin registros, solo CHR-RAM: para probar la PPU sola.
struct TestMapper final : Mapper {
    using Mapper::Mapper;
    u8 readPrg(u16) override { return 0; }
    void writeRegister(u16, u8) override {}
};

static void testPpuOptions() {
    CartData cart;
    cart.prg.assign(16384, 0);
    cart.prgRam.assign(8192, 0);
    cart.chr.assign(8192, 0);
    cart.chrIsRam = true;
    for (std::size_t i = 16; i < 24; ++i) cart.chr[i] = 0xFF;  // azulejo 1: color 1 en todo el cuadro
    TestMapper mapper{std::move(cart)};
    Ppu ppu;
    ppu.connect(&mapper);
    ppu.powerOn();
    auto frames = [&](int n) {
        for (const u64 end = ppu.frameCount + static_cast<u64>(n); ppu.frameCount < end;) ppu.tick();
    };
    frames(2);
    ppu.oam.fill(0xFF);
    for (std::size_t i = 0; i < 10; ++i) {  // 10 sprites en las líneas 51-58, separados 16 px
        ppu.oam[i * 4] = 50;
        ppu.oam[i * 4 + 1] = 1;
        ppu.oam[i * 4 + 2] = 0;
        ppu.oam[i * 4 + 3] = static_cast<u8>(i * 16 + 8);
    }
    auto poke = [&](u8 addr, u8 value) {
        ppu.writeRegister(0x2006, 0x3F);
        ppu.writeRegister(0x2006, addr);
        ppu.writeRegister(0x2007, value);
    };
    poke(0x00, 0x0F);  // fondo negro
    poke(0x11, 0x30);  // sprites en blanco
    ppu.writeRegister(0x2006, 0x20);
    ppu.writeRegister(0x2006, 0x00);
    ppu.writeRegister(0x2001, 0x1E);
    auto pixel = [&](int sprite) { return ppu.pixels[static_cast<std::size_t>(54 * kScreenW + sprite * 16 + 9)]; };

    frames(2);
    CHECK(pixel(0) == 0xFFFFFFFFu && pixel(7) == 0xFFFFFFFFu);
    CHECK(pixel(8) == 0xFF000000u && pixel(9) == 0xFF000000u);  // el chip solo dibuja 8 por línea
    ppu.spriteLimit = false;
    frames(2);
    CHECK(pixel(8) == 0xFFFFFFFFu && pixel(9) == 0xFFFFFFFFu);

    std::vector<u8> pal(192, 0);
    pal[0x30 * 3] = 1; pal[0x30 * 3 + 1] = 2; pal[0x30 * 3 + 2] = 3;
    CHECK(!ppu.setPalette(std::vector<u8>(100, 0)));
    CHECK(ppu.setPalette(pal));
    frames(1);
    CHECK(pixel(0) == 0xFF010203u);
    CHECK(ppu.setPalette({}));
    frames(1);
    CHECK(pixel(0) == 0xFFFFFFFFu);
}

static void testScaling() {
    const scaling::Rect full = scaling::source(0), crop = scaling::source(2);
    CHECK(full.w == 256 && full.h == 240);
    CHECK(crop.x == 8 && crop.y == 8 && crop.w == 240 && crop.h == 224);
    scaling::Rect d = scaling::destination(878, 720, full, 0, 0);
    CHECK(d.h == 720 && d.w > 877 && d.w <= 878);
    d = scaling::destination(878, 720, full, 0, 1);  // entero: 3 x 3
    CHECK(d.w == 768 && d.h == 720 && d.x == 55 && d.y == 0);
    d = scaling::destination(877, 720, full, 0, 1);  // el ancho de la ventana a escala 3
    CHECK(d.w == 768 && d.h == 720);
    d = scaling::destination(700, 720, full, 0, 1);  // no cabe 3x a lo ancho
    CHECK(d.w == 512 && d.h == 480);
    d = scaling::destination(960, 720, full, 1, 1);  // 4:3: 4x3 no cabe, queda cuadrado
    CHECK(d.w == 768 && d.h == 720);
    d = scaling::destination(1920, 1080, full, 1, 1);
    CHECK(d.w == 1280 && d.h == 960);
    d = scaling::destination(1920, 1080, full, 2, 0);
    CHECK(d.w == 1152 && d.h == 1080 && d.x == 384);
    d = scaling::destination(1920, 1080, full, 0, 2);
    CHECK(d.x == 0 && d.y == 0 && d.w == 1920 && d.h == 1080);

    const u32 diagonal[4] = {1, 0, 0, 1};
    u32 out2[16] = {};
    scaling::scale2x(diagonal, 2, 2, out2);
    const u32 want2[16] = {1, 1, 0, 0,  1, 0, 1, 0,  0, 1, 0, 1,  0, 0, 1, 1};  // la diagonal se redondea
    CHECK(std::equal(out2, out2 + 16, want2));
    const u32 corner[9] = {1, 1, 1,  1, 1, 2,  1, 2, 1};
    u32 big[81] = {};
    scaling::scale3x(corner, 3, 3, big);
    CHECK(big[5 * 9 + 5] == 2);  // esquina inferior derecha del píxel central: toma F y H
    const u32 flat[4] = {7, 7, 7, 7};
    u32 out3[36] = {};
    scaling::scale3x(flat, 2, 2, out3);
    bool same = true;
    for (const u32 p : out3) same = same && p == 7;
    CHECK(same);
}

int main() {
    testPpuOptions();
    testScaling();
    testHeader();
    testLibrary();
    testConfig();
    testSaves();
    if (fails) std::printf("%d fallos\n", fails);
    else std::printf("OK\n");
    return fails ? 1 : 0;
}
