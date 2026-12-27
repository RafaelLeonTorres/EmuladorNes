// Datos del cartucho e interfaz de los mappers.
#pragma once
#include <memory>
#include <string>
#include "common.h"

namespace nes {

enum class Mirroring : u8 { Horizontal, Vertical, SingleLow, SingleHigh, FourScreen };

struct CartData {
    std::vector<u8> prg;     // múltiplo de 16 KB, nunca vacío
    std::vector<u8> chr;     // CHR-ROM, o CHR-RAM de 8 KB si chrIsRam. Nunca vacío
    std::vector<u8> prgRam;  // $6000-$7FFF. Al menos 8 KB siempre
    bool chrIsRam = false;
    bool battery = false;
    int mapper = 0;
    int submapper = 0;
    Mirroring mirroring = Mirroring::Horizontal;  // la de la cabecera
};

class Mapper {
public:
    explicit Mapper(CartData data) : cart(std::move(data)), mirroring_(cart.mirroring) {}
    virtual ~Mapper() = default;

    // CPU: $4020-$FFFF. openBus = último valor en el bus; se devuelve si no responde nadie.
    // La base atiende $6000-$7FFF con cart.prgRam y llama a readPrg/writeRegister para $8000-$FFFF.
    virtual u8 cpuRead(u16 addr, u8 openBus);
    virtual void cpuWrite(u16 addr, u8 value);

    // PPU: $0000-$1FFF. La base usa chrOffset() y solo escribe si chrIsRam.
    virtual u8 ppuRead(u16 addr);
    virtual void ppuWrite(u16 addr, u8 value);

    // La PPU avisa cada dirección que pone en su bus ($0000-$3FFF) y en qué punto (contador que solo crece).
    virtual void ppuAddress(u16 /*addr*/, u64 /*dot*/) {}

    virtual bool irq() const { return false; }

    // Lectura de CHR sin efectos, para los sprites de más de la opción sin límite.
    virtual u8 ppuPeek(u16 addr) { return ppuRead(addr); }

    // Ganchos que casi ningún cartucho usa. La consola pregunta una vez, al cargar, cuáles necesita.
    virtual bool needsCpuClock() const { return false; }
    virtual void cpuClock() {}                                             // una vez por ciclo de CPU
    virtual bool ownsNametables() const { return false; }
    virtual u8 ntRead(u16 /*addr*/, const u8* /*ciram*/) { return 0; }     // $2000-$3EFF; ciram: los 2 KB de la consola
    virtual void ntWrite(u16 /*addr*/, u8 /*value*/, u8* /*ciram*/) {}
    virtual bool needsPpuLines() const { return false; }
    virtual void ppuLine(int /*line*/, bool /*rendering*/) {}              // al empezar cada línea (0-261)
    virtual void fetchPhase(bool /*sprites*/, bool /*tallSprites*/) {}     // en los puntos 257 y 321, antes de leer patrones
    virtual void reset() {}
    virtual void serialize(StateIO& s);  // la base guarda prgRam, CHR-RAM y mirroring_. Los derivados la llaman primero

    Mirroring mirroring() const { return mirroring_; }

    CartData cart;

protected:
    virtual u8 readPrg(u16 addr) = 0;                    // addr $8000-$FFFF
    virtual void writeRegister(u16 addr, u8 value) = 0;  // addr $8000-$FFFF
    virtual u32 chrOffset(u16 addr) { return addr; }     // addr $0000-$1FFF -> posición en cart.chr (la base aplica % tamaño)

    // Byte de PRG: banco de 'bankSize' bytes (se ajusta con % al número de bancos) + desplazamiento.
    u8 prgAt(u32 bank, u32 bankSize, u16 addr) const {
        const u32 count = static_cast<u32>(cart.prg.size()) / bankSize;
        if (count == 0) return cart.prg[(addr & (bankSize - 1)) % cart.prg.size()];  // PRG menor que el banco
        if (bank >= count) bank %= count;  // dividir solo si se sale: esto corre en cada lectura de PRG
        return cart.prg[bank * bankSize + (addr & (bankSize - 1))];
    }
    u32 prgBanks(u32 bankSize) const { return static_cast<u32>(cart.prg.size()) / bankSize; }

    Mirroring mirroring_;
};

// Lo que dice la cabecera iNES / NES 2.0, sin cargar el juego.
struct RomHeader {
    int mapper = 0;
    int submapper = 0;
    u64 prgBytes = 0;
    u64 chrBytes = 0;   // 0: el cartucho usa CHR-RAM
    bool battery = false;
    bool trainer = false;
    Mirroring mirroring = Mirroring::Horizontal;
};

// 'data' son los primeros 'size' bytes del archivo (bastan 16). false y mensaje en español si no es válida.
bool parseRomHeader(const u8* data, std::size_t size, RomHeader& out, std::string& error);
bool mapperSupported(int mapper);

// Lee un archivo iNES / NES 2.0. Devuelve nullptr y un mensaje en español si no es válido o el mapper no existe.
std::unique_ptr<Mapper> loadCartridge(const std::vector<u8>& file, std::string& error);

std::unique_ptr<Mapper> makeBasicMapper(CartData data);  // mappers.cpp: 0, 1, 2, 3, 7, 11, 66. nullptr si no es uno de esos
std::unique_ptr<Mapper> makeMmc3(CartData data);         // mmc3.cpp: 4
std::unique_ptr<Mapper> makeExtraMapper(CartData data);  // mappers_extra.cpp: 69, 71, 206. nullptr si no es uno de esos
std::unique_ptr<Mapper> makeMmc2(CartData data);         // mmc2.cpp: 9 y 10. nullptr si no es uno de esos
std::unique_ptr<Mapper> makeMmc5(CartData data);         // mmc5.cpp: 5

} // namespace nes
