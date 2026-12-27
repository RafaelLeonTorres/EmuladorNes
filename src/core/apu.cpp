// Implementación de la APU del 2A03.
#include "apu.h"

namespace nes {

Apu::Apu() {
    for (int i = 1; i < 31; i++)
        pulseTable_[i] = 95.52f / (8128.0f / i + 100.0f);
    for (int i = 1; i < 203; i++)
        tndTable_[i] = 163.67f / (24329.0f / i + 100.0f);
    pulseTable_[0] = 0.0f;
    tndTable_[0] = 0.0f;
    pulse_[0].onesComplement = true;
    powerOn();
}

void Apu::powerOn() {
    pulse_[0] = Pulse{};
    pulse_[1] = Pulse{};
    tri_ = Triangle{};
    noise_ = Noise{};
    dmc_ = Dmc{};
    pulse_[0].onesComplement = true;
    frameIrq_ = false;
    dmcIrq_ = false;
    cycle_ = 0;
    frameCycle_ = 0;
    frameValue_ = 0;
    frameResetIn_ = 0;
    mixDirty_ = true;
}

void Apu::reset() {
    writeRegister(0x4015, 0);
    frameIrq_ = false;
    writeRegister(0x4017, frameValue_);
}

int Apu::sweepTarget(const Pulse& p) const {
    const int delta = p.period >> p.sweepShift;
    return p.sweepNegate ? p.period - delta - (p.onesComplement ? 1 : 0) : p.period + delta;
}

void Apu::clockSweep(Pulse& p) {
    const int target = sweepTarget(p);
    if (p.sweepDivider == 0 && p.sweepOn && p.sweepShift && p.period >= 8 && target <= 0x7FF)
        p.period = static_cast<u16>(target < 0 ? 0 : target);
    if (p.sweepDivider == 0 || p.sweepReload) { p.sweepDivider = p.sweepPeriod; p.sweepReload = false; }
    else p.sweepDivider--;
}

u8 Apu::pulseLevel(const Pulse& p) const {
    static constexpr u8 kDuty[4] = {0b01000000, 0b01100000, 0b01111000, 0b10011111};  // se lee del bit 7 al 0
    if (!p.len.count || p.period < 8 || sweepTarget(p) > 0x7FF) return 0;
    return (kDuty[p.duty] >> (7 - p.step)) & 1 ? p.env.level() : 0;
}

void Apu::quarterFrame() {
    mixDirty_ = true;
    pulse_[0].env.clock();
    pulse_[1].env.clock();
    noise_.env.clock();
    if (tri_.reload) tri_.linear = tri_.linearReload;
    else if (tri_.linear) tri_.linear--;
    if (!tri_.control) tri_.reload = false;
}

void Apu::halfFrame() {
    mixDirty_ = true;
    pulse_[0].len.clock();
    pulse_[1].len.clock();
    tri_.len.clock();
    noise_.len.clock();
    clockSweep(pulse_[0]);
    clockSweep(pulse_[1]);
}

void Apu::tickFrameCounter() {
    if (frameResetIn_ && --frameResetIn_ == 0) {
        frameCycle_ = 0;
        if (frameValue_ & 0x80) { quarterFrame(); halfFrame(); }
        return;
    }
    frameCycle_++;
    const bool irqAllowed = !(frameValue_ & 0x40);
    if (!(frameValue_ & 0x80)) {
        switch (frameCycle_) {
            case 7457: case 22371: quarterFrame(); break;
            case 14913: quarterFrame(); halfFrame(); break;
            case 29828: if (irqAllowed) frameIrq_ = true; break;
            case 29829: if (irqAllowed) frameIrq_ = true; quarterFrame(); halfFrame(); break;
            case 29830: if (irqAllowed) frameIrq_ = true; frameCycle_ = 0; break;
            default: break;
        }
    } else {
        switch (frameCycle_) {
            case 7457: case 22371: quarterFrame(); break;
            case 14913: case 37281: quarterFrame(); halfFrame(); break;
            case 37282: frameCycle_ = 0; break;
            default: break;
        }
    }
}

void Apu::tick() {
    cycle_++;
    tickFrameCounter();
    for (Pulse& p : pulse_) p.len.settle();
    tri_.len.settle();
    noise_.len.settle();
    if (cycle_ & 1)
        for (Pulse& p : pulse_) {
            if (p.timer) p.timer--;
            else {
                p.timer = p.period;
                p.step = static_cast<u8>((p.step + 1) & 7);
                if (p.len.count) mixDirty_ = true;  // sin longitud el pulso está mudo en cualquier paso
            }
        }
    if (tri_.timer) tri_.timer--;
    else {
        tri_.timer = tri_.period;
        if (tri_.len.count && tri_.linear && tri_.period >= 2) { tri_.step = static_cast<u8>((tri_.step + 1) & 31); mixDirty_ = true; }
    }
    if (--noise_.timer == 0 || noise_.timer > noise_.period) {   // el segundo caso cubre el arranque en 0
        noise_.timer = noise_.period;
        const u16 bit = (noise_.shift ^ (noise_.shift >> (noise_.shortMode ? 6 : 1))) & 1;
        noise_.shift = (noise_.shift >> 1) | (bit << 14);
        if (noise_.len.count) mixDirty_ = true;
    }
    tickDmc();
}

void Apu::restartDmc() {
    dmc_.address = dmc_.startAddress;
    dmc_.left = dmc_.startLength;
}

bool Apu::dmcRequest() const {
    return !dmc_.bufferFull && dmc_.left > 0 && dmc_.delay == 0;
}

u16 Apu::dmcAddress() const {
    return dmc_.address;
}

void Apu::dmcDeliver(u8 v) {
    if (dmc_.left == 0) return;
    dmc_.buffer = v;
    dmc_.bufferFull = true;
    dmc_.address = dmc_.address == 0xFFFF ? 0x8000 : static_cast<u16>(dmc_.address + 1);
    if (--dmc_.left == 0) {
        if (dmc_.loop) restartDmc();
        else if (dmc_.irqOn) dmcIrq_ = true;
    }
}

void Apu::tickDmc() {
    if (dmc_.delay) dmc_.delay--;
    if (--dmc_.timer) return;
    dmc_.timer = dmc_.period;
    if (!dmc_.silence) {
        if (dmc_.shift & 1) { if (dmc_.level <= 125) dmc_.level = static_cast<u8>(dmc_.level + 2); }
        else if (dmc_.level >= 2) dmc_.level = static_cast<u8>(dmc_.level - 2);
        dmc_.shift >>= 1;
        mixDirty_ = true;
    }
    if (--dmc_.bits == 0) {
        dmc_.bits = 8;
        dmc_.silence = !dmc_.bufferFull;
        if (dmc_.bufferFull) { dmc_.shift = dmc_.buffer; dmc_.bufferFull = false; }
    }
}

void Apu::writePulse(Pulse& p, int reg, u8 v) {
    switch (reg) {
        case 0:
            p.duty = static_cast<u8>(v >> 6);
            p.env.write(v);
            p.len.haltNext = v & 0x20;
            break;
        case 1:
            p.sweepOn = v & 0x80;
            p.sweepPeriod = static_cast<u8>((v >> 4) & 7);
            p.sweepNegate = v & 8;
            p.sweepShift = static_cast<u8>(v & 7);
            p.sweepReload = true;
            break;
        case 2:
            p.period = static_cast<u16>((p.period & 0x700) | v);
            break;
        case 3:
            p.period = static_cast<u16>((p.period & 0xFF) | ((v & 7) << 8));
            p.len.load(v >> 3);
            p.step = 0;
            p.env.start = true;
            break;
        default: break;
    }
}

void Apu::writeRegister(u16 addr, u8 v) {
    mixDirty_ = true;
    // $4000-$4007: los dos pulsos
    if ((addr & 0xFFF8) == 0x4000) {
        writePulse(pulse_[(addr >> 2) & 1], static_cast<int>(addr & 3), v);
        return;
    }
    switch (addr) {
        case 0x4008:
            tri_.control = v & 0x80;
            tri_.len.haltNext = tri_.control;
            tri_.linearReload = static_cast<u8>(v & 0x7F);
            break;
        case 0x400A:
            tri_.period = static_cast<u16>((tri_.period & 0xF00) | v);
            break;
        case 0x400B:
            tri_.period = static_cast<u16>((tri_.period & 0xFF) | ((v & 7) << 8));
            tri_.len.load(v >> 3);
            tri_.reload = true;
            break;
        case 0x400C:
            noise_.env.write(v);
            noise_.len.haltNext = v & 0x20;
            break;
        case 0x400E:
            noise_.shortMode = v & 0x80;
            noise_.period = kNoisePeriod[v & 15];
            break;
        case 0x400F:
            noise_.len.load(v >> 3);
            noise_.env.start = true;
            break;
        case 0x4010:
            dmc_.irqOn = v & 0x80;
            dmc_.loop = v & 0x40;
            dmc_.period = kDmcPeriod[v & 15];
            if (!dmc_.irqOn) dmcIrq_ = false;
            break;
        case 0x4011:
            dmc_.level = v & 0x7F;
            break;
        case 0x4012:
            dmc_.startAddress = static_cast<u16>(0xC000 + v * 64);
            break;
        case 0x4013:
            dmc_.startLength = static_cast<u16>(v * 16 + 1);
            break;
        case 0x4015: {
            pulse_[0].len.enable(v & 1);
            pulse_[1].len.enable(v & 2);
            tri_.len.enable(v & 4);
            noise_.len.enable(v & 8);
            dmcIrq_ = false;
            if (!(v & 0x10)) dmc_.left = 0;
            else if (dmc_.left == 0) {
                restartDmc();
                dmc_.delay = (cycle_ & 1) ? 3 : 2;
            }
            break;
        }
        case 0x4017:
            frameValue_ = v;
            if (v & 0x40) frameIrq_ = false;
            frameResetIn_ = (cycle_ & 1) ? 4 : 3;
            break;
        default: break;  // las demás direcciones se ignoran
    }
}

u8 Apu::readStatus() {
    u8 status = 0;
    if (pulse_[0].len.count > 0) status |= 1;
    if (pulse_[1].len.count > 0) status |= 2;
    if (tri_.len.count > 0) status |= 4;
    if (noise_.len.count > 0) status |= 8;
    if (dmc_.left > 0) status |= 0x10;
    if (frameIrq_) status |= 0x40;
    if (dmcIrq_) status |= 0x80;
    frameIrq_ = false;
    return status;
}

float Apu::output() const {
    if (mixDirty_) {
        mix_ = mix();
        mixDirty_ = false;
    }
    return mix_;
}

void Apu::setVolumes(const std::array<float, 5>& volumes) {
    volume_ = volumes;
    flat_ = true;
    for (const float v : volume_) flat_ = flat_ && v == 1.0f;
    mixDirty_ = true;
}

float Apu::mix() const {
    const u8 p1 = pulseLevel(pulse_[0]), p2 = pulseLevel(pulse_[1]);
    // el triángulo entrega su posición actual aunque esté detenido
    const u8 t = tri_.step < 16 ? static_cast<u8>(15 - tri_.step) : static_cast<u8>(tri_.step - 16);
    const u8 n = (noise_.len.count && !(noise_.shift & 1)) ? noise_.env.level() : static_cast<u8>(0);
    if (flat_) {
        const std::size_t tndIndex = static_cast<std::size_t>(3) * t + static_cast<std::size_t>(2) * n + dmc_.level;
        return pulseTable_[static_cast<std::size_t>(p1) + p2] + tndTable_[tndIndex];
    }
    // Con volúmenes: la misma curva que las tablas, con niveles fraccionarios.
    const float p = volume_[0] * p1 + volume_[1] * p2;
    const float tnd = 3.0f * volume_[2] * t + 2.0f * volume_[3] * n + volume_[4] * dmc_.level;
    return (p > 0.0f ? 95.52f / (8128.0f / p + 100.0f) : 0.0f) + (tnd > 0.0f ? 163.67f / (24329.0f / tnd + 100.0f) : 0.0f);
}

void Apu::serialize(StateIO& s) {
    s.io(pulse_[0]);
    s.io(pulse_[1]);
    s.io(tri_);
    s.io(noise_);
    s.io(dmc_);
    s.io(cycle_);
    s.io(frameCycle_);
    s.io(frameValue_);
    s.io(frameResetIn_);
    s.io(frameIrq_);
    s.io(dmcIrq_);
    mixDirty_ = true;
}

} // namespace nes
