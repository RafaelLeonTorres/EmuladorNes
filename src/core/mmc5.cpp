// Mapper 5 (MMC5): PRG y CHR en varios tamaños, nametables propias, ExRAM, IRQ por línea y multiplicador.
// No están el sonido extra ni la pantalla partida ($5200-$5202), que casi ningún juego usa.
#include <array>
#include "mapper.h"

namespace nes {
namespace {

class Mmc5 final : public Mapper {
public:
    using Mapper::Mapper;

    bool needsPpuLines() const override { return true; }
    bool ownsNametables() const override { return true; }
    bool irq() const override { return pending_ && irqEnabled_; }

    void reset() override {
        prgMode_ = 3;
        prg_[3] = 0xFF;  // el vector de reset tiene que salir del último banco
        irqEnabled_ = pending_ = false;
    }

    void fetchPhase(bool sprites, bool tall) override {
        sprites_ = sprites;
        tall_ = tall;
    }

    // El chip cuenta líneas mirando las lecturas de la PPU; aquí la consola avisa al empezar cada una.
    void ppuLine(int line, bool rendering) override {
        fetching_ = rendering && (line < 240 || line == 261);
        if (!rendering || line >= 240) {
            inFrame_ = false;
        } else if (!inFrame_) {
            inFrame_ = true;
            lineCounter_ = 0;
            pending_ = false;
        } else if (++lineCounter_ == compare_) {
            pending_ = true;  // con compare_ = 0 nunca coincide
        }
    }

    u8 cpuRead(u16 addr, u8 openBus) override {
        if (addr >= 0x6000) {
            bool rom = false;
            const u32 bank = prgBank(addr, rom);
            return rom ? prgAt(bank, 8192, addr) : cart.prgRam[ramIndex(bank, addr)];
        }
        if (addr >= 0x5C00) return exMode_ >= 2 ? exram_[addr & 0x3FF] : openBus;
        if (addr == 0x5204) {
            const u8 status = static_cast<u8>((pending_ ? 0x80 : 0) | (inFrame_ ? 0x40 : 0));
            pending_ = false;
            return status;
        }
        if (addr == 0x5205) return static_cast<u8>(mulA_ * mulB_);
        if (addr == 0x5206) return static_cast<u8>((mulA_ * mulB_) >> 8);
        return openBus;
    }

    void cpuWrite(u16 addr, u8 value) override {
        if (addr >= 0x6000) {
            bool rom = false;
            const u32 bank = prgBank(addr, rom);
            if (!rom && protect1_ == 2 && protect2_ == 1) cart.prgRam[ramIndex(bank, addr)] = value;
            return;
        }
        if (addr >= 0x5C00) {
            // Modos 0 y 1: fuera del dibujo se escribe un cero. Modo 3: solo lectura.
            if (exMode_ != 3) exram_[addr & 0x3FF] = exMode_ < 2 && !inFrame_ ? 0 : value;
            return;
        }
        if (addr >= 0x5120 && addr <= 0x512B) {
            chr_[addr - 0x5120] = static_cast<u16>((chrHigh_ << 8) | value);
            lastSetB_ = addr >= 0x5128;
            return;
        }
        switch (addr) {
            case 0x5100: prgMode_ = value & 3; break;
            case 0x5101: chrMode_ = value & 3; break;
            case 0x5102: protect1_ = value & 3; break;
            case 0x5103: protect2_ = value & 3; break;
            case 0x5104: exMode_ = value & 3; break;
            case 0x5105: ntMap_ = value; break;
            case 0x5106: fillTile_ = value; break;
            case 0x5107: fillColor_ = value & 3; break;
            case 0x5113: ramBank_ = value & 7; break;
            case 0x5114: case 0x5115: case 0x5116: case 0x5117: prg_[addr - 0x5114] = value; break;
            case 0x5130: chrHigh_ = value & 3; break;
            case 0x5203: compare_ = value; break;
            case 0x5204: irqEnabled_ = (value & 0x80) != 0; break;
            case 0x5205: mulA_ = value; break;
            case 0x5206: mulB_ = value; break;
            default: break;
        }
    }

    u8 ppuRead(u16 addr) override {
        if (!extendedFetch()) return Mapper::ppuRead(addr);
        // Atributos extendidos: cada azulejo del fondo trae su propio banco de 4 KB.
        const u32 bank = (exTile_ & 0x3Fu) | (static_cast<u32>(chrHigh_) << 6);
        return cart.chr[(bank * 4096 + (addr & 0x0FFFu)) % cart.chr.size()];
    }

    u8 ntRead(u16 addr, const u8* ciram) override {
        const int page = (ntMap_ >> (((addr >> 10) & 3) * 2)) & 3;
        const u16 offset = addr & 0x03FF;
        if (extendedFetch()) {
            if (offset < 0x3C0) exTile_ = exram_[offset];
            else return static_cast<u8>((exTile_ >> 6) * 0x55);  // la paleta del azulejo en los cuatro cuadrantes
        }
        switch (page) {
            case 0: case 1: return ciram[page * 0x400 + offset];
            case 2: return exMode_ < 2 ? exram_[offset] : u8{0};
            default: return offset < 0x3C0 ? fillTile_ : static_cast<u8>(fillColor_ * 0x55);
        }
    }

    void ntWrite(u16 addr, u8 value, u8* ciram) override {
        const int page = (ntMap_ >> (((addr >> 10) & 3) * 2)) & 3;
        const u16 offset = addr & 0x03FF;
        if (page < 2) ciram[page * 0x400 + offset] = value;
        else if (page == 2 && exMode_ < 2) exram_[offset] = value;
    }

    void serialize(StateIO& s) override {
        Mapper::serialize(s);
        s.io(exram_); s.io(chr_); s.io(prg_);
        s.io(prgMode_); s.io(chrMode_); s.io(protect1_); s.io(protect2_); s.io(exMode_); s.io(ntMap_);
        s.io(fillTile_); s.io(fillColor_); s.io(ramBank_); s.io(chrHigh_); s.io(compare_); s.io(mulA_); s.io(mulB_);
        s.io(exTile_); s.io(lineCounter_);
        s.io(irqEnabled_); s.io(pending_); s.io(inFrame_); s.io(fetching_); s.io(sprites_); s.io(tall_); s.io(lastSetB_);
    }

private:
    u8 readPrg(u16 addr) override { return cpuRead(addr, 0); }  // la base no llega aquí: cpuRead está sobrescrito
    void writeRegister(u16, u8) override {}

    // Con sprites de 8x16 hay dos juegos de bancos: A para los sprites y B para el fondo.
    u32 chrOffset(u16 addr) override {
        const bool b = tall_ && (fetching_ ? !sprites_ : lastSetB_);
        switch (chrMode_) {
            case 0: return chr_[b ? 11 : 7] * 8192u + addr;
            case 1: return chr_[b ? 11 : (addr < 0x1000 ? 3 : 7)] * 4096u + (addr & 0x0FFFu);
            case 2: return chr_[b ? 9 + 2 * ((addr >> 11) & 1) : 1 + 2 * ((addr >> 11) & 3)] * 2048u + (addr & 0x07FFu);
            default: return chr_[b ? 8 + ((addr >> 10) & 3) : (addr >> 10) & 7] * 1024u + (addr & 0x03FFu);
        }
    }

    // Banco de 8 KB que se ve en addr ($6000-$FFFF) y si es ROM o RAM.
    u32 prgBank(u16 addr, bool& rom) const {
        if (addr < 0x8000) {
            rom = false;
            return ramBank_;
        }
        const int slot = (addr - 0x8000) >> 13;
        int reg = slot, span = 1;  // span: cuántos bancos de 8 KB cubre el registro
        if (prgMode_ == 0) { reg = 3; span = 4; }
        else if (prgMode_ == 1) { reg = slot < 2 ? 1 : 3; span = 2; }
        else if (prgMode_ == 2 && slot < 2) { reg = 1; span = 2; }
        const u8 value = prg_[static_cast<std::size_t>(reg)];
        rom = reg == 3 || (value & 0x80) != 0;  // $5117 siempre es ROM
        return static_cast<u32>(((value & 0x7F) & ~(span - 1)) + (slot & (span - 1)));
    }

    std::size_t ramIndex(u32 bank, u16 addr) const { return ((bank & 7u) * 8192u + (addr & 0x1FFFu)) % cart.prgRam.size(); }
    bool extendedFetch() const { return exMode_ == 1 && fetching_ && !sprites_; }

    std::array<u8, 1024> exram_{};
    std::array<u16, 12> chr_{};          // $5120-$512B, con los bits altos de $5130
    std::array<u8, 4> prg_{0, 0, 0, 0xFF};
    u8 prgMode_ = 3, chrMode_ = 0, protect1_ = 0, protect2_ = 0, exMode_ = 0, ntMap_ = 0;
    u8 fillTile_ = 0, fillColor_ = 0, ramBank_ = 0, chrHigh_ = 0, compare_ = 0, mulA_ = 0xFF, mulB_ = 0xFF;
    u8 exTile_ = 0, lineCounter_ = 0;
    bool irqEnabled_ = false, pending_ = false, inFrame_ = false, fetching_ = false;
    bool sprites_ = false, tall_ = false, lastSetB_ = false;
};

} // namespace

std::unique_ptr<Mapper> makeMmc5(CartData data) {
    return std::make_unique<Mmc5>(std::move(data));
}

} // namespace nes
