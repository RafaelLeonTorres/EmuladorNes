// Pruebas de los datos de la aplicación, sin ventana. Devuelve 0 si todo pasa.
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
#include "../src/core/mapper.h"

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

int main() {
    testHeader();
    testLibrary();
    testConfig();
    testSaves();
    if (fails) std::printf("%d fallos\n", fails);
    else std::printf("OK\n");
    return fails ? 1 : 0;
}
