// PPU 2C02 (NTSC), punto por punto.
#pragma once
#include "common.h"
#include "mapper.h"

namespace nes {

class Ppu {
public:
    void connect(Mapper* mapper) {
        mapper_ = mapper;
        ownNametables_ = mapper && mapper->ownsNametables();
        lineHooks_ = mapper && mapper->needsPpuLines();
    }
    void powerOn();  // todo a cero (memoria, registros, línea 0, punto 0, cuadro par)
    void reset();    // solo $2000, $2001, w, t, x y el búfer de $2007 a cero

    void tick();     // avanza UN punto

    u8 readRegister(u16 addr);               // addr $2000-$3FFF (usa addr & 7)
    void writeRegister(u16 addr, u8 value);

    bool nmiLine() const { return nmiOccurred_ && (ctrl_ & 0x80); }
    void serialize(StateIO& s);

    u64 frameCount = 0;                               // sube en la línea 240, punto 0: la imagen está completa
    std::array<u32, kScreenW * kScreenH> pixels{};    // 0xFFRRGGBB
    std::array<u8, 256> oam{};
    int scanline = 0;                                 // 0-239 visibles, 240 post, 241-260 vblank, 261 pre
    int dot = 0;                                      // 0-340
    u64 dots = 0;                                     // puntos desde el encendido; se pasa a Mapper::ppuAddress

    // Opciones de dibujo: no cambian el comportamiento del chip ni forman parte del estado guardado.
    bool spriteLimit = true;  // false: dibuja también los sprites que el chip descarta (menos parpadeo)
    // Colores de salida: 192 bytes (64 RGB, el énfasis se calcula), 1536 (512 RGB) o vacío = integrados.
    // false (y no cambia nada) si el tamaño es otro.
    bool setPalette(const std::vector<u8>& pal);

private:
    Mapper* mapper_ = nullptr;
    std::array<u8, 4096> vram_{};    // nametables: 2 KB normales; 4 KB si FourScreen
    std::array<u8, 32> palette_{};
    std::array<u8, 32> oam2_{};      // OAM secundaria
    u8 ctrl_ = 0, mask_ = 0, oamAddr_ = 0;
    bool nmiOccurred_ = false;       // bandera de vblank ($2002 bit 7)
    bool sprite0Hit_ = false, spriteOverflow_ = false;

#include "ppu_private.inc"  // resto del estado y ayudantes privados que defina quien implementa ppu.cpp
};

} // namespace nes
