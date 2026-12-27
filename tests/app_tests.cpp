// Pruebas de los datos de la aplicación, sin ventana. Devuelve 0 si todo pasa.
#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <vector>
#include "../src/app/cheats.h"
#include "../src/app/config.h"
#include "../src/app/files.h"
#include "../src/app/input.h"
#include "../src/app/library.h"
#include "../src/app/rewind.h"
#include "../src/app/saves.h"
#include "../src/app/scaling.h"
#include "../src/core/mapper.h"
#include "../src/core/nes.h"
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

static void testCore() {
    Cheat c;
    CHECK(decodeGameGenie("SXIOPO", c) && c.addr == 0x91D9 && c.data == 0xAD && c.compare == -1);
    CHECK(decodeGameGenie("zexpygla", c) && c.addr == 0x94A7 && c.data == 0x02 && c.compare == 0x03);
    CHECK(!decodeGameGenie("SXIOP", c) && !decodeGameGenie("SXIOPB", c));

    const auto console = std::make_unique<Nes>();
    std::string err;
    CHECK(console->load(fakeRom(0, 1, 1, false), err));
    console->runFrame();
    const auto full = console->saveState();
    const auto light = console->saveState(false);  // sin imagen
    CHECK(!light.empty() && full.size() == light.size() + kScreenW * kScreenH * 4);
    console->runFrame();
    CHECK(console->loadState(light) && console->saveState(false) == light);
    CHECK(console->loadState(full) && console->saveState() == full);

    // El código cambia lo que se lee de la ROM; con comparación, solo si el byte coincide.
    console->cheats = {{0x8000, 0x5A, -1}, {0x8001, 0x5B, 0x77}};
    CHECK(console->read(0x8000) == 0x5A && console->read(0x8001) == 0x00);
}

static void testRewind() {
    RewindBuffer r;
    std::vector<u8> s;
    r.push({1});
    CHECK(!r.enabled() && !r.pop(s));  // sin capacidad no guarda nada
    r.setCapacity(2);
    r.push({1});
    r.push({2});
    r.push({3});
    CHECK(r.size() == 2 && r.pop(s) && s == std::vector<u8>{3});
    CHECK(r.pop(s) && s == std::vector<u8>{2} && !r.pop(s));
    r.push({4});
    r.push({5});
    r.setCapacity(1);
    CHECK(r.size() == 1 && r.pop(s) && s == std::vector<u8>{5});
}

static void testCheats() {
    const fs::path dir = fs::temp_directory_path() / "nesemu_prueba_trucos";
    const std::string file = toUtf8(dir / "Juego.txt");
    CHECK(cheats::save(file, {{"SXIOPO", "Vidas infinitas", true}, {"ZEXPYGLA", "", false}}));
    const auto list = cheats::load(file);
    CHECK(list.size() == 2 && list[0].code == "SXIOPO" && list[0].name == "Vidas infinitas" && list[0].enabled);
    CHECK(list.size() == 2 && list[1].code == "ZEXPYGLA" && list[1].name.empty() && !list[1].enabled);
    CHECK(cheats::active(list).size() == 1);
    std::ofstream(toPath(file), std::ios::binary) << "1 sxiopo con minusculas\r\n1 ABC mal\nx SXIOPO\n\n";
    const auto typed = cheats::load(file);
    CHECK(typed.size() == 1 && typed[0].code == "SXIOPO" && typed[0].name == "con minusculas");
    CHECK(cheats::save(file, {}) && !fs::exists(toPath(file)));
    std::error_code ec;
    fs::remove_all(dir, ec);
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
    CHECK(r.hotKeys == Config{}.hotKeys && r.hotPad == Config{}.hotPad && r.keys2 == Config{}.keys2);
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
    Config k;  // controles: sin asignar, combinaciones y segundo teclado
    k.keys[IdxSelect] = SDL_SCANCODE_UNKNOWN;
    k.pad[IdxTurboB] = SDL_GAMEPAD_BUTTON_INVALID;
    k.keys2[IdxA] = SDL_SCANCODE_KP_1;
    k.swapPads = k.allowOpposite = true;
    k.turboHz = 30;
    k.hotKeys[HotMenu] = SDL_SCANCODE_F1;
    k.hotKeys[HotFast] = SDL_SCANCODE_UNKNOWN;
    k.hotPad[HotMenu] = 0;
    k.hotPad[HotShot] = kPadRT | padBit(SDL_GAMEPAD_BUTTON_GUIDE);
    CHECK(k.save(toUtf8(file)));
    Config m;
    CHECK(m.load(toUtf8(file)));
    CHECK(m.keys == k.keys && m.pad == k.pad && m.keys2 == k.keys2 && m.hotKeys == k.hotKeys && m.hotPad == k.hotPad);
    CHECK(m.swapPads && m.allowOpposite && m.turboHz == 30);
    Config e;  // emulación y audio
    e.fastSpeed = 8;
    e.slowPercent = 25;
    e.rewindSeconds = 0;
    e.runAhead = 2;
    e.mute = true;
    e.audioDevice = "Altavoces (USB = 2)";
    e.channelVolume = {0, 25, 50, 75, 100};
    CHECK(e.save(toUtf8(file)));
    Config n;
    CHECK(n.load(toUtf8(file)));
    CHECK(n.fastSpeed == 8 && n.slowPercent == 25 && n.rewindSeconds == 0 && n.runAhead == 2);
    CHECK(n.mute && n.audioDevice == e.audioDevice && n.channelVolume == e.channelVolume);
    std::ofstream(file, std::ios::binary) << "[video]\naspecto_tv = no\nsuavizado = si\n";  // claves antiguas
    Config old;
    CHECK(old.load(toUtf8(file)) && old.aspect == 2 && old.filter == 2);
    std::error_code ec;
    fs::remove(file, ec);
}

// La entrada con un mando virtual y el teclado de SDL escrito a mano.
static void testInput() {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!SDL_Init(SDL_INIT_GAMEPAD)) { CHECK(!"SDL_Init"); return; }
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    const SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
    SDL_Joystick* joy = SDL_OpenJoystick(id);
    CHECK(joy != nullptr);
    for (int a = 0; a < SDL_GAMEPAD_AXIS_COUNT; ++a)  // un gatillo suelto vale -32768
        SDL_SetJoystickVirtualAxis(joy, a, a >= SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? -32768 : 0);
    {
        Config c;
        Input input(c);
        SDL_Event added{};
        added.type = SDL_EVENT_GAMEPAD_ADDED;
        added.gdevice.which = id;
        input.handleEvent(added);
        CHECK(input.padCount() == 1);
        bool* keys = const_cast<bool*>(SDL_GetKeyboardState(nullptr));  // SDL no tiene teclado virtual
        auto step = [&] { SDL_UpdateGamepads(); input.update(); };
        auto pad = [&](SDL_GamepadButton b, bool down) { SDL_SetJoystickVirtualButton(joy, b, down); };
        auto trigger = [&](SDL_GamepadAxis a, bool down) {
            SDL_SetJoystickVirtualAxis(joy, a, static_cast<Sint16>(down ? 32767 : -32768));
        };

        pad(SDL_GAMEPAD_BUTTON_SOUTH, true);
        step();
        CHECK(input.buttons(0) == BtnA && input.buttons(1) == 0);
        c.swapPads = true;
        step();
        CHECK(input.buttons(0) == 0 && input.buttons(1) == BtnA);
        c.swapPads = false;
        pad(SDL_GAMEPAD_BUTTON_SOUTH, false);

        pad(SDL_GAMEPAD_BUTTON_DPAD_UP, true);
        pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true);
        step();
        CHECK(input.buttons(0) == 0);  // arriba+abajo no pasa
        c.allowOpposite = true;
        step();
        CHECK(input.buttons(0) == (BtnUp | BtnDown));
        c.allowOpposite = false;
        pad(SDL_GAMEPAD_BUTTON_DPAD_UP, false);
        pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN, false);

        // La consola no vuelve a filtrar: lee lo que le entrega la aplicación.
        const auto console = std::make_unique<Nes>();
        console->setButtons(0, BtnUp | BtnDown);
        console->write(0x4016, 1);
        console->write(0x4016, 0);
        int seen = 0;
        for (int i = 0; i < 8; ++i) seen |= (console->read(0x4016) & 1) << i;
        CHECK(seen == (BtnUp | BtnDown));

        c.keys2[IdxA] = SDL_SCANCODE_KP_1;
        keys[SDL_SCANCODE_KP_1] = true;
        step();
        CHECK(input.buttons(0) == 0 && input.buttons(1) == BtnA);
        keys[SDL_SCANCODE_KP_1] = false;

        pad(SDL_GAMEPAD_BUTTON_EAST, true);  // turbo A
        for (const int hz : {10, 15, 30}) {
            c.turboHz = hz;
            int on = 0;
            for (int i = 0; i < 60; ++i) {
                step();
                if (input.buttons(0) & BtnA) ++on;
            }
            CHECK(on >= 28 && on <= 32);  // encendido la mitad del tiempo
            int presses = 0;
            bool last = (input.buttons(0) & BtnA) != 0;
            for (int i = 0; i < 60; ++i) {
                step();
                const bool now = (input.buttons(0) & BtnA) != 0;
                if (now && !last) ++presses;
                last = now;
            }
            CHECK(presses >= hz - 1 && presses <= hz + 1);
        }
        pad(SDL_GAMEPAD_BUTTON_EAST, false);
        step();

        auto release = [&] {
            for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b) pad(static_cast<SDL_GamepadButton>(b), false);
            trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, false);
            trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, false);
            step();
        };
        pad(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
        pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true);
        step();
        CHECK(input.actions().menu && !input.actions().saveState);
        release();
        trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, true);
        pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true);
        step();
        CHECK(input.actions().saveState && !input.actions().menu);
        pad(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
        step();
        CHECK(!input.actions().menu);  // con LT pulsado, LB+RB no abre el menú
        release();
        c.hotPad[HotReset] = padBit(SDL_GAMEPAD_BUTTON_BACK) | padBit(SDL_GAMEPAD_BUTTON_START);
        pad(SDL_GAMEPAD_BUTTON_BACK, true);
        step();
        CHECK(!input.actions().reset);
        pad(SDL_GAMEPAD_BUTTON_START, true);
        step();
        CHECK(input.actions().reset);
        release();
        trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, true);
        step();
        CHECK(input.fastForward());
        release();
        CHECK(!input.fastForward());

        c.hotKeys[HotPause] = SDL_SCANCODE_Q;
        keys[SDL_SCANCODE_Q] = true;
        step();
        CHECK(input.actions().pause);
        keys[SDL_SCANCODE_Q] = false;
        c.hotKeys[HotMenu] = SDL_SCANCODE_F1;
        keys[SDL_SCANCODE_ESCAPE] = true;
        step();
        CHECK(input.actions().menu);  // Esc siempre abre el menú
        keys[SDL_SCANCODE_ESCAPE] = false;
        step();

        // Captura: lo que ya estaba pulsado no cuenta, y termina al soltar.
        Captured got;
        pad(SDL_GAMEPAD_BUTTON_SOUTH, true);
        step();
        input.beginCapture(Capture::Combo);
        step();
        CHECK(!input.takeCaptured(got) && input.buttons(0) == 0 && !input.actions().accept);
        trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, true);
        pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true);
        step();
        CHECK(!input.takeCaptured(got) && !input.actions().saveState);
        pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, false);
        step();
        CHECK(input.takeCaptured(got) && !got.cancelled);
        CHECK(got.combo == (kPadLT | padBit(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)));
        CHECK(!input.takeCaptured(got) && input.capturing() == Capture::None);
        release();

        input.beginCapture(Capture::Combo);
        pad(SDL_GAMEPAD_BUTTON_BACK, true);
        pad(SDL_GAMEPAD_BUTTON_START, true);
        pad(SDL_GAMEPAD_BUTTON_GUIDE, true);
        step();
        release();
        CHECK(input.takeCaptured(got) && std::popcount(got.combo) == 2);  // como mucho dos botones

        input.beginCapture(Capture::Button);
        pad(SDL_GAMEPAD_BUTTON_NORTH, true);
        step();
        release();
        CHECK(input.takeCaptured(got) && got.button == SDL_GAMEPAD_BUTTON_NORTH);

        auto tapKey = [&](SDL_Scancode sc) {
            input.beginCapture(Capture::Key);
            keys[sc] = true;
            step();
            CHECK(!input.takeCaptured(got));
            keys[sc] = false;
            step();
            CHECK(input.takeCaptured(got));
        };
        tapKey(SDL_SCANCODE_F9);
        CHECK(!got.cancelled && got.key == SDL_SCANCODE_F9);
        tapKey(SDL_SCANCODE_ESCAPE);
        CHECK(got.cancelled);
        tapKey(SDL_SCANCODE_DELETE);
        CHECK(!got.cancelled && got.key == SDL_SCANCODE_UNKNOWN);
    }
    SDL_CloseJoystick(joy);
    SDL_DetachVirtualJoystick(id);
    SDL_Quit();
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

int testMappers();  // mapper_tests.cpp: devuelve cuántas comprobaciones fallan

int main() {
    fails += testMappers();
    testCore();
    testRewind();
    testCheats();
    testPpuOptions();
    testScaling();
    testHeader();
    testLibrary();
    testConfig();
    testSaves();
    testInput();
    if (fails) std::printf("%d fallos\n", fails);
    else std::printf("OK\n");
    return fails ? 1 : 0;
}
