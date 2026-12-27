// Mappers 9 (MMC2) y 10 (MMC4): bancos de CHR de 4 KB con pestillos por dirección leída.
#include "mapper.h"

namespace nes {
namespace {

// El banco de CHR cambia después de que la PPU lee ciertos azulejos: $xFD8 elige el banco
// "FD" y $xFE8 el "FE". En el MMC2, la mitad $0000 solo reacciona a esa dirección exacta.
class Mmc2 final : public Mapper {
public:
    explicit Mmc2(CartData data) : Mapper(std::move(data)), mmc4_(cart.mapper == 10) {}

    u8 ppuRead(u16 addr) override {
        const u8 value = Mapper::ppuRead(addr);  // con el banco de antes
        const u16 row = addr & 0x0FF8;
        const int half = (addr >> 12) & 1;
        if ((row == 0x0FD8 || row == 0x0FE8) && (half == 1 || mmc4_ || (addr & 7) == 0))
            latch_[half] = (row == 0x0FE8) ? 1 : 0;
        return value;
    }

    // Sin mover el pestillo, para los sprites sin límite.
    u8 ppuPeek(u16 addr) override { return Mapper::ppuRead(addr); }

protected:
    void writeRegister(u16 addr, u8 value) override {
        switch (addr & 0xF000) {
            case 0xA000: prg_ = value & 0x0F; break;
            case 0xB000: chr_[0] = value & 0x1F; break;  // mitad $0000 con pestillo FD
            case 0xC000: chr_[1] = value & 0x1F; break;  // mitad $0000 con pestillo FE
            case 0xD000: chr_[2] = value & 0x1F; break;  // mitad $1000 con FD
            case 0xE000: chr_[3] = value & 0x1F; break;  // mitad $1000 con FE
            case 0xF000: mirroring_ = (value & 1) ? Mirroring::Horizontal : Mirroring::Vertical; break;
            default: break;  // 0x8000 y 0x9000: nada
        }
    }

    u8 readPrg(u16 addr) override {
        if (mmc4_) {
            if (addr < 0xC000) return prgAt(prg_, 16384, addr);
            return prgAt(prgBanks(16384) - 1, 16384, addr);
        }
        // MMC2: ventana de 8 KB en $8000 y los tres últimos bancos de 8 KB en orden.
        if (addr < 0xA000) return prgAt(prg_, 8192, addr);
        const u32 last = prgBanks(8192);
        if (addr < 0xC000) return prgAt(last - 3, 8192, addr);
        if (addr < 0xE000) return prgAt(last - 2, 8192, addr);
        return prgAt(last - 1, 8192, addr);
    }

    u32 chrOffset(u16 addr) override {
        const int half = (addr >> 12) & 1;
        return static_cast<u32>(chr_[half * 2 + latch_[half]]) * 4096 + (addr & 0x0FFF);
    }

    void serialize(StateIO& s) override {
        Mapper::serialize(s);
        s.io(prg_);
        s.io(chr_);
        s.io(latch_);  // mmc4_ no se guarda: sale de la cabecera
    }

    bool mmc4_;
    u8 prg_ = 0;
    std::array<u8, 4> chr_{};
    std::array<u8, 2> latch_{1, 1};  // 0 = FD, 1 = FE
};

} // namespace

std::unique_ptr<Mapper> makeMmc2(CartData data) {
    if (data.mapper == 9 || data.mapper == 10)
        return std::make_unique<Mmc2>(std::move(data));
    return nullptr;
}

} // namespace nes
