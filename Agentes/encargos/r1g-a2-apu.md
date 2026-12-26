<!-- pensar: 0 -->
# Encargo: `src/core/apu.cpp`

Lee `src/core/apu.h` y `src/core/apu_private.inc` (ya está terminado: es el contrato, no lo cambies). Después escribe `src/core/apu.cpp` con Write, de una sola vez, sin buscar nada más. Donde hay código, cópialo.

- Constructor: llena las tablas (`pulseTable_[i] = 95.52f / (8128.0f / i + 100.0f)`, `tndTable_[i] = 163.67f / (24329.0f / i + 100.0f)`, posición 0 en 0), `pulse_[0].onesComplement = true` y llama a `powerOn()`.
- `powerOn()`: canales a su valor inicial (`pulse_[0] = Pulse{}`, etc.; vuelve a poner `onesComplement` en el 0), `frameIrq_ = dmcIrq_ = false`, `cycle_ = 0`, `frameCycle_ = 0`, `frameValue_ = 0`, `frameResetIn_ = 0`.
- `reset()`: `writeRegister(0x4015, 0)`, `frameIrq_ = false`, `writeRegister(0x4017, frameValue_)`.

`tick()`, en este orden exacto:
```cpp
cycle_++;
tickFrameCounter();
for (Pulse& p : pulse_) p.len.settle();
tri_.len.settle(); noise_.len.settle();
if (cycle_ & 1)
    for (Pulse& p : pulse_) { if (p.timer) p.timer--; else { p.timer = p.period; p.step = (p.step + 1) & 7; } }
if (tri_.timer) tri_.timer--;
else { tri_.timer = tri_.period; if (tri_.len.count && tri_.linear && tri_.period >= 2) tri_.step = (tri_.step + 1) & 31; }
if (--noise_.timer == 0 || noise_.timer > noise_.period) {   // el segundo caso cubre el arranque en 0
    noise_.timer = noise_.period;
    const u16 bit = (noise_.shift ^ (noise_.shift >> (noise_.shortMode ? 6 : 1))) & 1;
    noise_.shift = (noise_.shift >> 1) | (bit << 14);
}
tickDmc();
```

`tickFrameCounter()`:
```cpp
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
```

`quarterFrame()`: `env.clock()` de los dos pulsos y del ruido; triángulo: `if (tri_.reload) tri_.linear = tri_.linearReload; else if (tri_.linear) tri_.linear--; if (!tri_.control) tri_.reload = false;`.
`halfFrame()`: `len.clock()` de los cuatro canales y `clockSweep` de los dos pulsos.

Barrido:
```cpp
int Apu::sweepTarget(const Pulse& p) const {
    const int delta = p.period >> p.sweepShift;
    return p.sweepNegate ? p.period - delta - (p.onesComplement ? 1 : 0) : p.period + delta;
}
void Apu::clockSweep(Pulse& p) {
    const int target = sweepTarget(p);
    if (p.sweepDivider == 0 && p.sweepOn && p.sweepShift && p.period >= 8 && target <= 0x7FF) p.period = static_cast<u16>(target < 0 ? 0 : target);
    if (p.sweepDivider == 0 || p.sweepReload) { p.sweepDivider = p.sweepPeriod; p.sweepReload = false; }
    else p.sweepDivider--;
}
u8 Apu::pulseLevel(const Pulse& p) const {
    static constexpr u8 kDuty[4] = {0b01000000, 0b01100000, 0b01111000, 0b10011111};  // se lee del bit 7 al 0
    if (!p.len.count || p.period < 8 || sweepTarget(p) > 0x7FF) return 0;
    return (kDuty[p.duty] >> (7 - p.step)) & 1 ? p.env.level() : 0;
}
```
`writePulse`: reg 0: `duty = v >> 6; env.write(v); len.haltNext = v & 0x20;`. reg 1: `sweepOn = v & 0x80; sweepPeriod = (v >> 4) & 7; sweepNegate = v & 8; sweepShift = v & 7; sweepReload = true;`. reg 2: 8 bits bajos de `period`. reg 3: bits 8-10 de `period`, `len.load(v >> 3)`, `step = 0`, `env.start = true`.

`writeRegister(addr, v)`:
- $4000-$4003 y $4004-$4007: `writePulse(pulse_[(addr >> 2) & 1], addr & 3, v)`.
- $4008: `tri_.control = v & 0x80; tri_.len.haltNext = tri_.control; tri_.linearReload = v & 0x7F`. $400A: periodo bajo. $400B: periodo alto, `len.load(v >> 3)`, `tri_.reload = true`.
- $400C: `env.write(v)`, `len.haltNext = v & 0x20`. $400E: `shortMode = v & 0x80`, `period = kNoisePeriod[v & 15]`. $400F: `len.load(v >> 3)`, `env.start = true`.
- $4010: `irqOn = v & 0x80`, `loop = v & 0x40`, `period = kDmcPeriod[v & 15]`; si `!irqOn`, `dmcIrq_ = false`. $4011: `level = v & 0x7F`. $4012: `startAddress = 0xC000 + v * 64`. $4013: `startLength = v * 16 + 1`.
- $4015: `enable` de los cuatro canales con los bits 0-3; `dmcIrq_ = false`; bit 4 apagado: `dmc_.left = 0`; encendido y `left == 0`: `restartDmc()` y `dmc_.delay = (cycle_ & 1) ? 3 : 2`.
- $4017: `frameValue_ = v; if (v & 0x40) frameIrq_ = false; frameResetIn_ = (cycle_ & 1) ? 4 : 3;`.
- Las demás direcciones se ignoran.

`readStatus()`: bits 0-3 si `len.count > 0` (pulso 1, pulso 2, triángulo, ruido); bit 4 `dmc_.left > 0`; bit 6 `frameIrq_`; bit 7 `dmcIrq_`. Después `frameIrq_ = false`.

DMC:
```cpp
void Apu::restartDmc() { dmc_.address = dmc_.startAddress; dmc_.left = dmc_.startLength; }
bool Apu::dmcRequest() const { return !dmc_.bufferFull && dmc_.left > 0 && dmc_.delay == 0; }
void Apu::dmcDeliver(u8 v) {
    if (dmc_.left == 0) return;
    dmc_.buffer = v; dmc_.bufferFull = true;
    dmc_.address = dmc_.address == 0xFFFF ? 0x8000 : dmc_.address + 1;
    if (--dmc_.left == 0) { if (dmc_.loop) restartDmc(); else if (dmc_.irqOn) dmcIrq_ = true; }
}
void Apu::tickDmc() {
    if (dmc_.delay) dmc_.delay--;
    if (--dmc_.timer) return;
    dmc_.timer = dmc_.period;
    if (!dmc_.silence) {
        if (dmc_.shift & 1) { if (dmc_.level <= 125) dmc_.level += 2; }
        else if (dmc_.level >= 2) dmc_.level -= 2;
        dmc_.shift >>= 1;
    }
    if (--dmc_.bits == 0) {
        dmc_.bits = 8;
        dmc_.silence = !dmc_.bufferFull;
        if (dmc_.bufferFull) { dmc_.shift = dmc_.buffer; dmc_.bufferFull = false; }
    }
}
```
`dmcAddress()`: `dmc_.address`.

`output()`: `p = pulseLevel(pulse_[0]) + pulseLevel(pulse_[1])`; triángulo `t = step < 16 ? 15 - step : step - 16` (siempre, aunque esté detenido); ruido `n = (len.count && !(shift & 1)) ? env.level() : 0`; devuelve `pulseTable_[p] + tndTable_[3 * t + 2 * n + dmc_.level]`.

`serialize`: `s.io(pulse_[0]); s.io(pulse_[1]); s.io(tri_); s.io(noise_); s.io(dmc_);` (son estructuras simples), y `cycle_`, `frameCycle_`, `frameValue_`, `frameResetIn_`, `frameIrq_`, `dmcIrq_`.

Agrega `static_cast` donde haga falta para no tener avisos.
