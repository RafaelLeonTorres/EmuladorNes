// Mappers extra: 71 (Camerica), 206 (Namco 108), 69 (Sunsoft FME-7).
#include "mapper.h"

namespace nes {
namespace {

// 71: Camerica. Banco de PRG de 16 KB en $8000; el último banco queda fijo en $C000.
class Camerica final : public Mapper {
public:
    using Mapper::Mapper;
protected:
    u8 readPrg(u16 addr) override {
        if (addr < 0xC000) return prgAt(bank_, 16384, addr);
        return prgAt(prgBanks(16384) - 1, 16384, addr);
    }
    void writeRegister(u16 addr, u8 value) override {
        if (addr >= 0xC000) {
            bank_ = value & 0x0F;
        } else if (addr >= 0x9000 && addr <= 0x9FFF) {
            mirroring_ = (value & 0x10) ? Mirroring::SingleHigh : Mirroring::SingleLow;
        }
    }
    void serialize(StateIO& s) override { Mapper::serialize(s); s.io(bank_); }
    u8 bank_ = 0;
};

// 206: Namco 108. Registros de 8 bytes: dirección par selecciona, impar escribe.
class Namco108 final : public Mapper {
public:
    using Mapper::Mapper;
protected:
    u8 readPrg(u16 addr) override {
        if (addr < 0xA000) return prgAt(reg_[6] & 0x0F, 8192, addr);
        if (addr < 0xC000) return prgAt(reg_[7] & 0x0F, 8192, addr);
        const u32 banks = prgBanks(8192);
        if (addr < 0xE000) return prgAt(banks - 2, 8192, addr);  // penúltimo banco fijo
        return prgAt(banks - 1, 8192, addr);                     // último banco fijo
    }
    void writeRegister(u16 addr, u8 value) override {
        if (addr > 0x9FFF) return;
        if ((addr & 1) == 0) sel_ = value & 7;
        else reg_[sel_] = value;
    }
    u32 chrOffset(u16 addr) override {
        if (addr < 0x0800) return static_cast<u32>(reg_[0] & 0x3E) * 1024 + addr;
        if (addr < 0x1000) return static_cast<u32>(reg_[1] & 0x3E) * 1024 + (addr - 0x0800);
        const u32 slot = 2 + ((addr - 0x1000) >> 10);
        return static_cast<u32>(reg_[slot] & 0x3F) * 1024 + (addr & 0x03FF);
    }
    void serialize(StateIO& s) override {
        Mapper::serialize(s);
        s.io(reg_);
        s.io(sel_);
    }
    u8 reg_[8] = {};
    u8 sel_ = 0;
};

// 69: Sunsoft FME-7. Comando en $8000-$9FFF, valor en $A000-$BFFF.
class Fme7 final : public Mapper {
public:
    using Mapper::Mapper;

    u8 cpuRead(u16 addr, u8 openBus) override {
        if (addr >= 0x6000 && addr <= 0x7FFF) {
            if ((ramSel_ & 0x40) == 0) return prgAt(ramSel_ & 0x3F, 8192, addr);  // PRG-ROM en $6000
            if ((ramSel_ & 0x80) == 0) return openBus;                            // RAM apagada
            return cart.prgRam[(addr - 0x6000) % cart.prgRam.size()];
        }
        return Mapper::cpuRead(addr, openBus);
    }

    void cpuWrite(u16 addr, u8 value) override {
        if (addr >= 0x6000 && addr <= 0x7FFF) {
            if ((ramSel_ & 0xC0) != 0xC0) return;  // solo escribe en RAM habilitada
            cart.prgRam[(addr - 0x6000) % cart.prgRam.size()] = value;
            return;
        }
        Mapper::cpuWrite(addr, value);
    }

    bool needsCpuClock() const override { return true; }
    void cpuClock() override {
        if (irqRunning_) {
            if (irqCounter_ == 0 && irqEnabled_) irqPending_ = true;  // al desbordar a 0xFFFF avisa
            --irqCounter_;
        }
    }
    bool irq() const override { return irqPending_; }

protected:
    u8 readPrg(u16 addr) override {
        if (addr < 0xC000) {
            if (addr < 0xA000) return prgAt(prg_[0] & 0x3F, 8192, addr);
            return prgAt(prg_[1] & 0x3F, 8192, addr);
        }
        if (addr < 0xE000) return prgAt(prg_[2] & 0x3F, 8192, addr);
        return prgAt(prgBanks(8192) - 1, 8192, addr);  // último banco siempre fijo
    }

    u32 chrOffset(u16 addr) override { return chr_[addr >> 10] * 1024u + (addr & 0x03FFu); }

    void writeRegister(u16 addr, u8 value) override {
        if (addr <= 0x9FFF) {
            command_ = value & 0x0F;
        } else if (addr <= 0xBFFF) {
            apply(value);
        }
        // $C000-$FFFF: el sonido se ignora.
    }

    void serialize(StateIO& s) override {
        Mapper::serialize(s);
        s.io(chr_);
        s.io(prg_);
        s.io(command_);
        s.io(ramSel_);
        s.io(irqEnabled_);
        s.io(irqRunning_);
        s.io(irqPending_);
        s.io(irqCounter_);
    }

private:
    void apply(u8 value) {
        if (command_ < 8) {
            chr_[command_] = value;
        } else if (command_ == 8) {
            ramSel_ = value;
        } else if (command_ <= 11) {
            prg_[command_ - 9] = value & 0x3F;
        } else if (command_ == 12) {
            switch (value & 3) {
                case 0: mirroring_ = Mirroring::Vertical; break;
                case 1: mirroring_ = Mirroring::Horizontal; break;
                case 2: mirroring_ = Mirroring::SingleLow; break;
                default: mirroring_ = Mirroring::SingleHigh; break;
            }
        } else if (command_ == 13) {
            irqEnabled_ = value & 1;
            irqRunning_ = value & 0x80;
            irqPending_ = false;  // escribir el control limpia la IRQ pendiente
        } else if (command_ == 14) {
            irqCounter_ = static_cast<u16>((irqCounter_ & 0xFF00) | value);
        } else {
            irqCounter_ = static_cast<u16>((irqCounter_ & 0x00FF) | (static_cast<u16>(value) << 8));
        }
    }

    u8 chr_[8] = {};
    u8 prg_[3] = {};
    u8 command_ = 0;
    u8 ramSel_ = 0;
    bool irqEnabled_ = false;
    bool irqRunning_ = false;
    bool irqPending_ = false;
    u16 irqCounter_ = 0;
};

} // namespace

std::unique_ptr<Mapper> makeExtraMapper(CartData data) {
    switch (data.mapper) {
        case 69:  return std::make_unique<Fme7>(std::move(data));
        case 71:  return std::make_unique<Camerica>(std::move(data));
        case 206: return std::make_unique<Namco108>(std::move(data));
        default:  return nullptr;
    }
}

} // namespace nes
