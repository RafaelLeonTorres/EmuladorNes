// Pruebas de los mappers: cada banco lleva su número escrito y se mira qué aparece en cada ventana.
#include <array>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "../src/core/mapper.h"

using namespace nes;

namespace {

int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FALLA en mapper_tests.cpp:%d: %s\n", __LINE__, #x); ++fails; } } while (0)

// PRG con el número de banco de 8 KB en cada byte; CHR con el de 1 KB. chr8 = 0 es CHR-RAM.
std::unique_ptr<Mapper> cart(int mapper, int prg16, int chr8) {
    const std::size_t prg = static_cast<std::size_t>(prg16) * 16384, chr = static_cast<std::size_t>(chr8) * 8192;
    std::vector<u8> rom(16 + prg + chr, 0);
    rom[0] = 'N'; rom[1] = 'E'; rom[2] = 'S'; rom[3] = 0x1A;
    rom[4] = static_cast<u8>(prg16);
    rom[5] = static_cast<u8>(chr8);
    rom[6] = static_cast<u8>((mapper & 15) << 4);
    rom[7] = static_cast<u8>(mapper & 0xF0);
    for (std::size_t i = 0; i < prg; ++i) rom[16 + i] = static_cast<u8>(i / 8192);
    for (std::size_t i = 0; i < chr; ++i) rom[16 + prg + i] = static_cast<u8>(i / 1024);
    std::string error;
    auto m = loadCartridge(rom, error);
    if (!m) std::printf("mapper %d: %s\n", mapper, error.c_str());
    return m;
}

// Los cuatro bancos de 8 KB visibles en $8000-$FFFF.
bool prgIs(Mapper& m, int a, int b, int c, int d) {
    return m.cpuRead(0x8000, 0) == a && m.cpuRead(0xA000, 0) == b && m.cpuRead(0xC000, 0) == c && m.cpuRead(0xE000, 0) == d;
}

// Guarda, deja que 'spoil' estropee los registros y comprueba que al cargar vuelve 'check'.
template <class Spoil, class Check>
bool roundTrip(Mapper& m, Spoil spoil, Check check) {
    auto out = StateIO::writer();
    m.serialize(out);
    spoil();
    auto in = StateIO::reader(out.take());
    m.serialize(in);
    return in.ok() && in.atEnd() && check();
}

void test71() {
    auto m = cart(71, 8, 0);
    CHECK(m);
    if (!m) return;
    CHECK(prgIs(*m, 0, 1, 14, 15));
    m->cpuWrite(0xC000, 3);
    CHECK(prgIs(*m, 6, 7, 14, 15));
    m->cpuWrite(0x8000, 5);  // ahí no hay registro
    CHECK(prgIs(*m, 6, 7, 14, 15));
    m->cpuWrite(0x9000, 0x10);
    CHECK(m->mirroring() == Mirroring::SingleHigh);
    m->cpuWrite(0x9000, 0);
    CHECK(m->mirroring() == Mirroring::SingleLow);
    CHECK(roundTrip(*m, [&] { m->cpuWrite(0xC000, 1); }, [&] { return prgIs(*m, 6, 7, 14, 15); }));
}

void test206() {
    auto m = cart(206, 8, 8);
    CHECK(m);
    if (!m) return;
    const auto set = [&](u8 reg, u8 value) { m->cpuWrite(0x8000, reg); m->cpuWrite(0x8001, value); };
    CHECK(m->cpuRead(0xC000, 0) == 14 && m->cpuRead(0xE000, 0) == 15);
    set(6, 5);
    set(7, 9);
    CHECK(prgIs(*m, 5, 9, 14, 15));
    set(0, 9);  // banco de 2 KB: se ignora el bit 0
    set(1, 12);
    for (u8 i = 0; i < 4; ++i) set(static_cast<u8>(2 + i), static_cast<u8>(20 + i));
    CHECK(m->ppuRead(0x0000) == 8 && m->ppuRead(0x0400) == 9 && m->ppuRead(0x0800) == 12 && m->ppuRead(0x0C00) == 13);
    CHECK(m->ppuRead(0x1000) == 20 && m->ppuRead(0x1400) == 21 && m->ppuRead(0x1800) == 22 && m->ppuRead(0x1C00) == 23);
    m->cpuWrite(0xA000, 1);  // $A000 no hace nada: el mirroring es el de la placa
    CHECK(m->mirroring() == Mirroring::Horizontal && !m->irq());
    CHECK(roundTrip(*m, [&] { set(6, 1); set(2, 1); }, [&] { return prgIs(*m, 5, 9, 14, 15) && m->ppuRead(0x1000) == 20; }));
}

void test69() {
    auto m = cart(69, 8, 16);
    CHECK(m);
    if (!m) return;
    const auto cmd = [&](u8 command, u8 value) { m->cpuWrite(0x8000, command); m->cpuWrite(0xA000, value); };
    for (u8 i = 0; i < 8; ++i) cmd(i, static_cast<u8>(100 + i));
    for (int i = 0; i < 8; ++i) CHECK(m->ppuRead(static_cast<u16>(i * 0x400)) == 100 + i);
    cmd(9, 3);
    cmd(10, 4);
    cmd(11, 5);
    CHECK(prgIs(*m, 3, 4, 5, 15));

    cmd(8, 7);  // ROM en $6000
    CHECK(m->cpuRead(0x6000, 0) == 7);
    m->cpuWrite(0x6000, 0x55);
    cmd(8, 0x40);  // RAM sin habilitar: no responde nadie
    CHECK(m->cpuRead(0x6000, 0xAB) == 0xAB);
    cmd(8, 0xC0);
    CHECK(m->cpuRead(0x6000, 0) == 0);  // lo escrito sobre la ROM no llegó a la RAM
    m->cpuWrite(0x6000, 0x55);
    CHECK(m->cpuRead(0x6000, 0) == 0x55);

    const Mirroring kinds[4] = {Mirroring::Vertical, Mirroring::Horizontal, Mirroring::SingleLow, Mirroring::SingleHigh};
    for (u8 i = 0; i < 4; ++i) {
        cmd(12, i);
        CHECK(m->mirroring() == kinds[i]);
    }

    CHECK(m->needsCpuClock());
    cmd(14, 2);
    cmd(15, 0);
    cmd(13, 0x81);
    m->cpuClock();
    m->cpuClock();
    CHECK(!m->irq());  // 2 -> 1 -> 0
    m->cpuClock();
    CHECK(m->irq());  // 0 -> 0xFFFF
    cmd(13, 0x81);
    CHECK(!m->irq());
    CHECK(roundTrip(*m, [&] { cmd(9, 1); cmd(0, 1); }, [&] { return prgIs(*m, 3, 4, 5, 15) && m->ppuRead(0) == 100; }));
}

void test9() {
    auto m = cart(9, 8, 16);
    CHECK(m);
    if (!m) return;
    m->cpuWrite(0xA000, 2);
    CHECK(prgIs(*m, 2, 13, 14, 15));
    for (u8 i = 0; i < 4; ++i) m->cpuWrite(static_cast<u16>(0xB000 + i * 0x1000), static_cast<u8>(1 + i));
    // Bancos de 4 KB: el banco n empieza en el de 1 KB número 4n. Los pestillos arrancan en FE.
    CHECK(m->ppuRead(0x0000) == 8 && m->ppuRead(0x1000) == 16);
    CHECK(m->ppuRead(0x0FD8) == 11);  // se lee con el banco de antes...
    CHECK(m->ppuRead(0x0000) == 4);   // ...y luego cambia a FD
    CHECK(m->ppuRead(0x0FE8) == 7 && m->ppuRead(0x0000) == 8);
    m->ppuRead(0x0FD9);               // en la mitad baja el MMC2 solo mira la dirección exacta
    CHECK(m->ppuRead(0x0000) == 8);
    m->ppuRead(0x1FDA);               // en la alta, los ocho bytes
    CHECK(m->ppuRead(0x1000) == 12);
    m->ppuPeek(0x1FE8);               // mirar no mueve el pestillo
    CHECK(m->ppuRead(0x1000) == 12);
    m->ppuRead(0x1FEF);
    CHECK(m->ppuRead(0x1000) == 16);
    m->cpuWrite(0xF000, 1);
    CHECK(m->mirroring() == Mirroring::Horizontal);
    m->cpuWrite(0xF000, 0);
    CHECK(m->mirroring() == Mirroring::Vertical);
    m->ppuRead(0x1FD8);
    CHECK(roundTrip(*m, [&] { m->ppuRead(0x1FE8); m->cpuWrite(0xA000, 0); },
                    [&] { return prgIs(*m, 2, 13, 14, 15) && m->ppuRead(0x1000) == 12; }));
}

void test10() {
    auto m = cart(10, 8, 16);
    CHECK(m);
    if (!m) return;
    m->cpuWrite(0xA000, 2);
    CHECK(prgIs(*m, 4, 5, 14, 15));
    m->cpuWrite(0xB000, 1);
    m->cpuWrite(0xC000, 2);
    m->ppuRead(0x0FDF);  // el MMC4 usa los ocho bytes también abajo
    CHECK(m->ppuRead(0x0000) == 4);
    m->cpuWrite(0x6000, 0x77);
    CHECK(m->cpuRead(0x6000, 0) == 0x77);
}

void test5() {
    auto m = cart(5, 8, 16);
    CHECK(m);
    if (!m) return;
    const auto w = [&](int addr, int value) { m->cpuWrite(static_cast<u16>(addr), static_cast<u8>(value)); };
    CHECK(m->cpuRead(0xE000, 0) == 15);  // al encender, $5117 apunta al último banco
    w(0x5100, 3);
    for (int i = 0; i < 4; ++i) w(0x5114 + i, 0x80 | (2 + i));
    CHECK(prgIs(*m, 2, 3, 4, 5));
    w(0x5100, 2);  // 16 KB de $5115 (sin el bit 0) y dos bancos de 8 KB
    w(0x5115, 0x87);
    CHECK(prgIs(*m, 6, 7, 4, 5));
    w(0x5100, 1);
    w(0x5117, 0x89);
    CHECK(prgIs(*m, 6, 7, 8, 9));
    w(0x5100, 0);
    CHECK(prgIs(*m, 8, 9, 10, 11));

    w(0x5100, 3);
    w(0x5113, 1);
    w(0x6000, 0x11);  // protegida
    CHECK(m->cpuRead(0x6000, 0) == 0);
    w(0x5102, 2);
    w(0x5103, 1);
    w(0x6000, 0x11);
    w(0x5114, 1);  // bit 7 a cero: el banco 1 de RAM se ve en $8000
    CHECK(m->cpuRead(0x8000, 0) == 0x11);

    // CHR: juego A en $5120-$5127 y juego B en $5128-$512B.
    w(0x5101, 3);
    for (int i = 0; i < 8; ++i) w(0x5120 + i, 10 + i);
    for (int i = 0; i < 4; ++i) w(0x5128 + i, 50 + i);
    m->ppuLine(0, true);
    m->fetchPhase(false, false);
    CHECK(m->ppuRead(0x0000) == 10 && m->ppuRead(0x1C00) == 17);  // sprites de 8x8: siempre A
    m->fetchPhase(false, true);
    CHECK(m->ppuRead(0x0000) == 50 && m->ppuRead(0x1C00) == 53);  // fondo con sprites de 8x16: B
    m->fetchPhase(true, true);
    CHECK(m->ppuRead(0x1C00) == 17);
    w(0x5101, 2);
    CHECK(m->ppuRead(0x0000) == 22 && m->ppuRead(0x0800) == 26);
    w(0x5101, 1);
    CHECK(m->ppuRead(0x0000) == 52 && m->ppuRead(0x1000) == 68);
    w(0x5101, 0);
    CHECK(m->ppuRead(0x0400) == 9);  // banco 17 de 8 KB sobre 16: vuelve a empezar

    std::array<u8, 2048> ciram{};
    ciram[0] = 0xA0;
    ciram[0x400] = 0xB1;
    const auto nt = [&](int addr) { return m->ntRead(static_cast<u16>(addr), ciram.data()); };
    m->ppuLine(241, true);
    w(0x5105, 0xE4);  // tablas: página 0, página 1, ExRAM y relleno
    CHECK(nt(0x2000) == 0xA0 && nt(0x2400) == 0xB1);
    w(0x5104, 2);
    w(0x5C00, 0x42);
    CHECK(m->cpuRead(0x5C00, 0) == 0x42 && nt(0x2800) == 0);  // como RAM no sirve de nametable
    w(0x5104, 0);
    CHECK(nt(0x2800) == 0x42);
    w(0x5106, 0x77);
    w(0x5107, 2);
    CHECK(nt(0x2C00) == 0x77 && nt(0x2FC0) == 0xAA);
    m->ntWrite(0x2401, 0x33, ciram.data());
    CHECK(ciram[0x401] == 0x33);

    w(0x5104, 2);
    w(0x5C05, 0xC2);  // atributos extendidos: paleta 3 y banco de 4 KB número 2
    w(0x5104, 1);
    m->ppuLine(0, true);
    m->fetchPhase(false, false);
    nt(0x2005);
    CHECK(nt(0x23C1) == 0xFF);
    CHECK(m->ppuRead(0x0000) == 8 && m->ppuRead(0x1400) == 9);

    w(0x5203, 3);
    w(0x5204, 0x80);
    m->ppuLine(241, true);
    m->ppuLine(261, true);
    for (int line = 0; line < 3; ++line) m->ppuLine(line, true);
    CHECK(!m->irq());
    m->ppuLine(3, true);
    CHECK(m->irq());
    CHECK(m->cpuRead(0x5204, 0) == 0xC0);  // leer apaga la pendiente
    CHECK(!m->irq() && m->cpuRead(0x5204, 0) == 0x40);
    m->ppuLine(240, true);
    CHECK(m->cpuRead(0x5204, 0) == 0);

    w(0x5205, 200);
    w(0x5206, 100);
    CHECK(m->cpuRead(0x5205, 0) == (20000 & 0xFF) && m->cpuRead(0x5206, 0) == (20000 >> 8));
    CHECK(roundTrip(*m, [&] { w(0x5105, 0); w(0x5205, 1); },
                    [&] { return m->cpuRead(0x5205, 0) == (20000 & 0xFF) && nt(0x2C00) == 0x77; }));
}

} // namespace

int testMappers() {
    test71();
    test206();
    test69();
    test9();
    test10();
    test5();
    return fails;
}
