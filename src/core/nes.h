// La consola completa: une CPU, PPU, APU, cartucho y controles.
#pragma once
#include <memory>
#include <string>
#include "apu.h"
#include "common.h"
#include "cpu.h"
#include "genie.h"
#include "mapper.h"
#include "ppu.h"
#include "resampler.h"

namespace nes {

// Orden en que la NES lee los botones: el bit 0 sale primero.
enum Button : u8 { BtnA = 0x01, BtnB = 0x02, BtnSelect = 0x04, BtnStart = 0x08, BtnUp = 0x10, BtnDown = 0x20, BtnLeft = 0x40, BtnRight = 0x80 };

class Nes final : public CpuBus {
public:
    Nes();
    Nes(const Nes&) = delete;
    Nes& operator=(const Nes&) = delete;

    bool load(const std::vector<u8>& romFile, std::string& error);  // si falla, conserva el juego anterior
    bool loaded() const { return mapper != nullptr; }
    void powerOn();
    void reset();
    void runFrame();                               // hasta que ppu.frameCount cambie. No hace nada sin juego
    void setButtons(int player, u8 buttons);       // player 0 o 1; combinación de Button
    const u32* framebuffer() const { return ppu.pixels.data(); }

    // Vacío si no hay juego. Sin imagen ocupa 20 veces menos; al cargarlo se conserva la que hay.
    std::vector<u8> saveState(bool picture = true);
    // Si los datos no son válidos devuelve false y NO altera la partida. resetAudio=false: run-ahead.
    bool loadState(const std::vector<u8>& data, bool resetAudio = true);

    // CpuBus
    u8 read(u16 addr) override;
    void write(u16 addr, u8 value) override;
    bool nmiLine() const override { return ppu.nmiLine(); }
    bool irqLine() const override { return apu.irq() || (mapper && mapper->irq()); }

    u8 peek(u16 addr) const;                       // para pruebas: RAM y $6000-$FFFF sin efectos ni ciclos

    Cpu cpu;
    Ppu ppu;
    Apu apu;
    Resampler audio;
    std::unique_ptr<Mapper> mapper;
    std::vector<Cheat> cheats;                     // Game Genie: cambian lo que se lee de $8000-$FFFF
    bool audioOn = true;                           // false en los cuadros que no deben sonar

private:
    void beforeAccess();                           // 2 puntos de PPU + APU
    void afterAccess();                            // 1 punto de PPU
    u8 busRead(u16 addr);                          // decodifica la dirección, sin avanzar el reloj
    void busWrite(u16 addr, u8 value);
    void runDma(u16 haltedAddr);                   // OAM DMA y DMC DMA; se llama desde read() antes de la lectura real
    void serialize(StateIO& s);

    std::array<u8, 2048> ram_{};
    u8 openBus_ = 0;
    std::array<u8, 2> buttons_{};
    std::array<u8, 2> shift_{};
    bool strobe_ = false;
    bool oamDmaPending_ = false;
    u8 oamDmaPage_ = 0;
    bool inDma_ = false;
    u64 cycle_ = 0;                                // ciclos de CPU; par = ciclo "get", impar = ciclo "put"
    u32 romCrc_ = 0;                               // identifica el juego dentro del estado guardado
    bool cpuClocked_ = false;                      // el cartucho cuenta ciclos de CPU
};

} // namespace nes
