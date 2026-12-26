// Mappers básicos: 0 (NROM), 1 (MMC1), 2 (UxROM), 3 (CNROM), 7 (AxROM), 11, 66.
#include "mapper.h"

namespace nes {
namespace {

// 0: NROM. PRG de 16 KB repetido en ambas ventanas, o los 32 KB completos.
class Nrom final : public Mapper {
public:
    using Mapper::Mapper;
protected:
    u8 readPrg(u16 addr) override {
        return prgAt(0, cart.prg.size() >= 32768 ? 32768u : 16384u, addr);
    }
    void writeRegister(u16, u8) override {}
};

// 2: UxROM. Banco de 16 KB seleccionable en $8000; el último queda fijo en $C000.
class UxRom final : public Mapper {
public:
    using Mapper::Mapper;
protected:
    u8 readPrg(u16 addr) override {
        if (addr < 0xC000) return prgAt(bank_, 16384, addr);
        return prgAt(prgBanks(16384) - 1, 16384, addr);
    }
    void writeRegister(u16, u8 value) override { bank_ = value; }
    void serialize(StateIO& s) override { Mapper::serialize(s); s.io(bank_); }
    u8 bank_ = 0;
};

// 3: CNROM. PRG fijo; banco CHR de 8 KB.
class CnRom final : public Mapper {
public:
    using Mapper::Mapper;
protected:
    u8 readPrg(u16 addr) override {
        return prgAt(0, cart.prg.size() >= 32768 ? 32768u : 16384u, addr);
    }
    void writeRegister(u16, u8 value) override { chrBank_ = value; }
    u32 chrOffset(u16 addr) override {
        return static_cast<u32>(chrBank_) * 8192 + addr;  // la base aplica % tamaño
    }
    void serialize(StateIO& s) override { Mapper::serialize(s); s.io(chrBank_); }
    u8 chrBank_ = 0;
};

// 7: AxROM. Banco de PRG de 32 KB; bit 4 del registro elige la ventana espejada.
class AxRom final : public Mapper {
public:
    using Mapper::Mapper;
protected:
    u8 readPrg(u16 addr) override { return prgAt(bank_, 32768, addr); }
    void writeRegister(u16, u8 value) override {
        bank_ = value & 7;
        mirroring_ = (value & 0x10) ? Mirroring::SingleHigh : Mirroring::SingleLow;
    }
    void serialize(StateIO& s) override { Mapper::serialize(s); s.io(bank_); }
    u8 bank_ = 0;
};

// 11: PRG de 32 KB en el nibble bajo, CHR de 8 KB en el alto.
class Map11 final : public Mapper {
public:
    using Mapper::Mapper;
protected:
    u8 readPrg(u16 addr) override { return prgAt(value_ & 3, 32768, addr); }
    void writeRegister(u16, u8 value) override { value_ = value; }
    u32 chrOffset(u16 addr) override {
        return static_cast<u32>(value_ >> 4) * 8192 + addr;
    }
    void serialize(StateIO& s) override { Mapper::serialize(s); s.io(value_); }
    u8 value_ = 0;
};

// 66: igual que 11 pero con los nibbles cambiados.
class Map66 final : public Mapper {
public:
    using Mapper::Mapper;
protected:
    u8 readPrg(u16 addr) override { return prgAt((value_ >> 4) & 3, 32768, addr); }
    void writeRegister(u16, u8 value) override { value_ = value; }
    u32 chrOffset(u16 addr) override {
        return static_cast<u32>(value_ & 3) * 8192 + addr;
    }
    void serialize(StateIO& s) override { Mapper::serialize(s); s.io(value_); }
    u8 value_ = 0;
};

// 1: MMC1. Registro de desplazamiento de 5 bits; la quinta escritura se guarda
// según la dirección. No se modela el glitch de dos escrituras en ciclos seguidos:
// Mapper no recibe información de ciclos.
class Mmc1 final : public Mapper {
public:
    using Mapper::Mapper;

    u8 cpuRead(u16 addr, u8 openBus) override {
        if (addr >= 0x6000 && addr <= 0x7FFF) {
            if (prg_ & 0x10) return openBus;  // bit 4 del registro PRG apaga la PRG-RAM
            if (cart.prgRam.size() == 32768)
                return cart.prgRam[ramBank() * 8192 + (addr & 0x1FFF)];
        }
        return Mapper::cpuRead(addr, openBus);
    }

    void cpuWrite(u16 addr, u8 value) override {
        if (addr >= 0x6000 && addr <= 0x7FFF) {
            if (prg_ & 0x10) return;
            if (cart.prgRam.size() == 32768) {
                cart.prgRam[ramBank() * 8192 + (addr & 0x1FFF)] = value;
                return;
            }
        }
        Mapper::cpuWrite(addr, value);
    }

protected:
    void writeRegister(u16 addr, u8 value) override {
        if (value & 0x80) {
            shift_ = 0;
            bit_ = 0;
            control_ |= 0x0C;  // al resetear queda en modo PRG 3 y CHR de 4 KB
            return;
        }
        shift_ |= static_cast<u32>(value & 1) << bit_;
        if (++bit_ < 5) return;
        switch (addr & 0xE000) {
            case 0x8000: control_ = static_cast<u8>(shift_);
                         mirroring_ = mirroringFromControl(); break;
            case 0xA000: chr0_ = static_cast<u8>(shift_); break;
            case 0xC000: chr1_ = static_cast<u8>(shift_); break;
            default:     prg_ = static_cast<u8>(shift_); break;
        }
        shift_ = 0;
        bit_ = 0;
    }

    u8 readPrg(u16 addr) override {
        const u32 mode = (control_ >> 2) & 3;
        const u32 banks = prgBanks(16384);
        // PRG de 512 KB (SUROM): el bit 4 de chr0 elige la mitad de 256 KB,
        // también para los bancos "fijos".
        const u32 half = (cart.prg.size() == 524288 && (chr0_ & 0x10)) ? banks / 2 : 0;
        u32 bank;
        if (addr >= 0xC000) {
            if (mode == 3) bank = cart.prg.size() == 524288 ? half + 15 : banks - 1;  // último banco fijo
            else if (mode == 2) bank = (prg_ & 0xF) + half;  // $C000 cambiable
            else bank = (prg_ & 0xE) + 1 + half;             // ventana de 32 KB
        } else {
            if (mode == 2) bank = half;                      // primer banco fijo
            else if (mode == 3) bank = (prg_ & 0xF) + half;  // $8000 cambiable
            else bank = (prg_ & 0xE) + half;                 // ventana de 32 KB
        }
        return prgAt(bank, 16384, addr);
    }

    u32 chrOffset(u16 addr) override {
        if ((control_ & 0x10) == 0)  // CHR de 8 KB: banco chr0 & 0x1E
            return static_cast<u32>(chr0_ & 0x1E) * 4096 + addr;
        // Dos bancos de 4 KB: chr0 el primero, chr1 el segundo.
        const u32 bank = (addr < 0x1000) ? (chr0_ & 0x1F) : chr1_;
        return bank * 4096 + (addr & 0x0FFF);
    }

    void serialize(StateIO& s) override {
        Mapper::serialize(s);
        s.io(control_); s.io(chr0_); s.io(chr1_); s.io(prg_);
        s.io(shift_); s.io(bit_);
    }

    u32 ramBank() const { return (chr0_ >> 2) & 3; }  // con 32 KB de PRG-RAM, el banco son chr0 bits 2-3
    Mirroring mirroringFromControl() const {
        switch (control_ & 3) {
            case 0: return Mirroring::SingleLow;
            case 1: return Mirroring::SingleHigh;
            case 2: return Mirroring::Vertical;
            default: return Mirroring::Horizontal;
        }
    }

    u8 control_ = 0x0C;
    u8 chr0_ = 0, chr1_ = 0, prg_ = 0;
    u32 shift_ = 0, bit_ = 0;
};

} // namespace

std::unique_ptr<Mapper> makeBasicMapper(CartData data) {
    switch (data.mapper) {
        case 0:  return std::make_unique<Nrom>(std::move(data));
        case 1:  return std::make_unique<Mmc1>(std::move(data));
        case 2:  return std::make_unique<UxRom>(std::move(data));
        case 3:  return std::make_unique<CnRom>(std::move(data));
        case 7:  return std::make_unique<AxRom>(std::move(data));
        case 11: return std::make_unique<Map11>(std::move(data));
        case 66: return std::make_unique<Map66>(std::move(data));
        default: return nullptr;
    }
}

} // namespace nes
