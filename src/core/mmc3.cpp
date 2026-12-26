// Mapper 4 (MMC3): PRG en bancos de 8 KB, CHR en bancos de 1 KB e IRQ por A12 de la PPU.
#include "mapper.h"

namespace nes {
namespace {

class Mmc3 final : public Mapper {
public:
    using Mapper::Mapper;

    u8 cpuRead(u16 addr, u8 openBus) override {
        if (addr >= 0x6000 && addr <= 0x7FFF && !ramEnabled_) return openBus;
        return Mapper::cpuRead(addr, openBus);
    }

    void cpuWrite(u16 addr, u8 value) override {
        if (addr >= 0x6000 && addr <= 0x7FFF && (!ramEnabled_ || ramProtected_)) return;
        Mapper::cpuWrite(addr, value);
    }

    // Contador IRQ: se reinicia al pasar de A12=0 a A12=1 si la bajada duró >= 10 puntos.
    void ppuAddress(u16 addr, u64 dot) override {
        if (addr & 0x1000) {
            if (!a12High_ && dot - lowSince_ >= 10) clockCounter();
            a12High_ = true;
        } else if (a12High_) {
            a12High_ = false;
            lowSince_ = dot;
        }
    }

    bool irq() const override { return irq_; }

protected:
    void writeRegister(u16 addr, u8 value) override {
        switch (addr & 0xE001) {  // el bit 0 separa el registro par del impar
            case 0x8000:  // bits 0-2: registro, 6: modo PRG, 7: inversión CHR
                control_ = value;
                break;
            case 0x8001:
                regs_[control_ & 7] = value;
                break;
            case 0xA000:  // FourScreen lo fija el PCB del cartucho, no se toca
                if (mirroring_ != Mirroring::FourScreen)
                    mirroring_ = (value & 1) ? Mirroring::Horizontal : Mirroring::Vertical;
                break;
            case 0xA001:
                ramEnabled_ = (value & 0x80) != 0;
                ramProtected_ = (value & 0x40) != 0;
                break;
            case 0xC000:
                latch_ = value;
                break;
            case 0xC001:
                counter_ = 0;
                reload_ = true;
                break;
            case 0xE000:
                enabled_ = false;
                irq_ = false;
                break;
            default:      // 0xE001
                enabled_ = true;
                break;
        }
    }

    u8 readPrg(u16 addr) override {
        const u32 banks = prgBanks(8192);
        const u32 penultimate = banks - 2;
        const u32 last = banks - 1;
        const bool mode1 = (control_ & 0x40) != 0;
        u32 bank;
        switch (addr & 0xE000) {
            case 0x8000: bank = mode1 ? penultimate : (regs_[6] & 0x3F); break;
            case 0xA000: bank = regs_[7] & 0x3F; break;
            case 0xC000: bank = mode1 ? (regs_[6] & 0x3F) : penultimate; break;
            default:     bank = last; break;
        }
        return prgAt(bank, 8192, addr);
    }

    u32 chrOffset(u16 addr) override {
        const u32 a = (control_ & 0x80) ? (addr ^ 0x1000) : addr;  // CHR invertido
        const u32 slot = a >> 10;  // bancos de 1 KB: R0/R1 forman pares
        u32 bank = (slot < 4) ? regs_[slot >> 1] : regs_[slot - 2];
        if (slot < 4) bank = (slot & 1) ? (bank | 1u) : (bank & 0xFEu);
        return bank * 1024 + (a & 0x3FF);  // la base aplica % tamaño: vale con CHR-RAM
    }

    void serialize(StateIO& s) override {
        Mapper::serialize(s);
        for (u8& r : regs_) s.io(r);
        s.io(control_); s.io(latch_); s.io(counter_);
        s.io(reload_); s.io(enabled_); s.io(irq_);
        s.io(ramEnabled_); s.io(ramProtected_);
        s.io(a12High_); s.io(lowSince_);
    }

    void clockCounter() {
        if (counter_ == 0 || reload_) counter_ = latch_;
        else --counter_;
        reload_ = false;
        if (counter_ == 0 && enabled_) irq_ = true;
    }

    u8 regs_[8] = {0, 2, 4, 5, 6, 7, 0, 1};  // valores de arranque del MMC3 real
    u8 control_ = 0;
    u8 latch_ = 0;
    u16 counter_ = 0;
    bool reload_ = false, enabled_ = false, irq_ = false;
    bool ramEnabled_ = true, ramProtected_ = false;  // $A001 arranca en 0x80
    bool a12High_ = false;
    u64 lowSince_ = 0;
};

} // namespace

std::unique_ptr<Mapper> makeMmc3(CartData data) {
    return std::make_unique<Mmc3>(std::move(data));
}

} // namespace nes
