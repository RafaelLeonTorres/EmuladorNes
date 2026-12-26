// Cpu 2A03: ciclo, interrupciones, pila y direccionamiento. El execute() está en cpu_execute.cpp.
#include "cpu.h"

namespace nes {

void Cpu::powerOn() {
    pc = 0;
    a = x = y = 0;
    s = 0;
    p = FlagU | FlagI;
    cycles = 0;
    jammed = false;
    prevNmiLine_ = false;
    nmiPending_ = prevNmiPending_ = false;
    irqReady_ = prevIrqReady_ = false;
    reset();
}

void Cpu::reset() {
    jammed = false;
    p |= FlagI;
    read(pc); read(pc);
    // S baja 3 sin escribir en la pila; se pagan como 3 lecturas fantasma.
    for (int i = 0; i < 3; ++i) { read(pc); --s; }
    const u16 lo = read(0xFFFC);
    const u16 hi = read(0xFFFD);
    pc = static_cast<u16>(lo | (hi << 8));
    // 7 ciclos ya pagados: no debe saltarse la primera instrucción del vector.
    prevNmiPending_ = false;
    nmiPending_ = false;
    irqReady_ = false;
    prevIrqReady_ = false;
}

void Cpu::sampleInterrupts() {
    prevNmiPending_ = nmiPending_;
    const bool line = bus_.nmiLine();
    if (line && !prevNmiLine_) nmiPending_ = true;
    prevNmiLine_ = line;
    prevIrqReady_ = irqReady_;
    irqReady_ = bus_.irqLine() && !(p & FlagI);
}

u8 Cpu::read(u16 addr) {
    const u8 v = bus_.read(addr);
    ++cycles;
    sampleInterrupts();
    return v;
}

void Cpu::write(u16 addr, u8 value) {
    bus_.write(addr, value);
    ++cycles;
    sampleInterrupts();
}

void Cpu::step() {
    if (jammed) { read(pc); return; }
    if (prevNmiPending_ || prevIrqReady_) { interrupt(false); return; }
    execute(read(pc++));
}

// brk=false: IRQ/NMI al final del step (7 ciclos). brk=true: BRK/KBK (opcode ya leído).
// El vector se elige después de empujar el PC: una NMI que llegue durante el push usa $FFFA.
void Cpu::interrupt(bool brk) {
    if (!brk) { read(pc); read(pc); }          // las 2 instrucción no ejecutadas
    else { read(pc++); }                        // byte ignorado tras el opcode BRK
    push(static_cast<u8>(pc >> 8));
    push(static_cast<u8>(pc & 0xFF));
    // El vector se decide una vez: una NMI que llegue durante el push de P o del PC no se pierde.
    const bool nmi = nmiPending_; if (nmi) nmiPending_ = false;
    const u16 vec = nmi ? 0xFFFA : 0xFFFE;
    u8 flags = p | FlagU;
    if (brk) flags |= FlagB;                   // PHP / BRK
    else flags &= ~FlagB;                      // IRQ / NMI
    p |= FlagI;                                // I se activa tras el último ciclo de push
    push(flags);
    const u16 lo = read(vec);
    const u16 hi = read(vec + 1);
    pc = static_cast<u16>(lo | (hi << 8));
    prevNmiPending_ = false;
    prevIrqReady_ = false;
}

// --- Pila ---

u8 Cpu::pull() {
    ++s;
    return read(static_cast<u16>(0x0100 + s));
}

void Cpu::push(u8 v) {
    write(static_cast<u16>(0x0100 + s), v);
    --s;
}

u16 Cpu::pull16() {
    const u16 lo = pull();
    const u16 hi = pull();
    return static_cast<u16>(lo | (hi << 8));
}

void Cpu::push16(u16 v) {
    push(static_cast<u8>(v >> 8));
    push(static_cast<u8>(v & 0xFF));
}

// --- Banderas y operaciones (sin modo decimal: ADC/SBC siempre binarios) ---

void Cpu::setNZ(u8 v) {
    p = static_cast<u8>((p & ~(FlagN | FlagZ)) | (v ? 0 : FlagZ) | (v & 0x80));
}

void Cpu::adc(u8 v) {
    const u32 c = p & FlagC;
    const u32 t = a + v + c;
    p = static_cast<u8>((p & ~(FlagC | FlagV | FlagN | FlagZ))
                      | (t > 0xFF ? FlagC : 0)
                      | (((~(a ^ v)) & (a ^ t)) & 0x80 ? FlagV : 0)
                      | (t & 0xFF ? 0 : FlagZ)
                      | (t & 0x80));
    a = static_cast<u8>(t);
}

void Cpu::sbc(u8 v) { adc(static_cast<u8>(~v)); }

void Cpu::cmp(u8 reg, u8 v) {
    const u32 t = reg - v;
    p = static_cast<u8>((p & ~(FlagC | FlagN | FlagZ))
                      | (t < 0x100 ? FlagC : 0)
                      | ((t & 0xFF) ? 0 : FlagZ)
                      | (static_cast<u8>(t) & 0x80));
}

// Rotaciones puras: devuelven el valor nuevo y dejan C/N/Z listos.
u8 Cpu::asl(u8 v) { const u8 r = static_cast<u8>(v << 1); setC(v & 0x80); setNZ(r); return r; }
u8 Cpu::lsr(u8 v) { const u8 r = v >> 1; setC(v & 1); setNZ(r); return r; }
u8 Cpu::rol(u8 v) { const u8 r = static_cast<u8>((v << 1) | (p & FlagC)); setC(v & 0x80); setNZ(r); return r; }
u8 Cpu::ror(u8 v) { const u8 r = static_cast<u8>((v >> 1) | ((p & FlagC) << 7)); setC(v & 1); setNZ(r); return r; }
void Cpu::setC(bool c) { p = static_cast<u8>(c ? (p | FlagC) : (p & ~FlagC)); }

// --- Direccionamiento: devuelve la dirección efectiva tras pagar los ciclos reales ---

u16 Cpu::addrImm() { return pc++; }

u16 Cpu::addrZp() { return read(pc++); }

u16 Cpu::addrZpX() {
    const u16 dir = read(pc++);
    read(dir);                                   // lectura falsa sin índice (SIEMPRE)
    return static_cast<u8>(dir + x);             // vuelta en 8 bits, sin cruce de página
}

u16 Cpu::addrZpY() {
    const u16 dir = read(pc++);
    read(dir);
    return static_cast<u8>(dir + y);
}

u16 Cpu::addrAbs() {
    const u16 lo = read(pc++);
    const u16 hi = read(pc++);
    return static_cast<u16>(lo | (hi << 8));
}

u16 Cpu::addrAbsX(int mode) {
    const u16 base = addrAbs();
    const u16 idx = static_cast<u16>(base + x);
    if (idx >> 8 != base >> 8 || mode != rd) read(static_cast<u16>((base & 0xFF00) | (idx & 0xFF)));
    return idx;
}

u16 Cpu::addrAbsY(int mode) {
    const u16 base = addrAbs();
    const u16 idx = static_cast<u16>(base + y);
    if (idx >> 8 != base >> 8 || mode != rd) read(static_cast<u16>((base & 0xFF00) | (idx & 0xFF)));
    return idx;
}

u16 Cpu::addrIdY(int mode) {
    const u16 dir = read(pc++);
    const u16 lo = read(dir);                    // el puntero da la vuelta en página cero
    const u16 hi = read(static_cast<u8>(dir + 1));
    const u16 base = static_cast<u16>(lo | (hi << 8));
    const u16 idx = static_cast<u16>(base + y);
    if (idx >> 8 != base >> 8 || mode != rd) read(static_cast<u16>((base & 0xFF00) | (idx & 0xFF)));
    return idx;
}

u16 Cpu::addrIdX() {
    const u16 dir = read(pc++);
    read(dir);
    const u16 p0 = static_cast<u8>(dir + x);     // el puntero se indexa con vuelta en 8 bits
    const u16 lo = read(p0);
    const u16 hi = read(static_cast<u8>(p0 + 1));
    return static_cast<u16>(lo | (hi << 8));
}

// --- Saltos ---

// El byte de desplazamiento se lee siempre (no tomado = 2 ciclos, tomado = 3, cruce = 4).
void Cpu::branch(bool taken) {
    const i16 offset = static_cast<i8>(read(pc++));
    if (!taken) return;
    // Una IRQ recién aparecida no interrumpe la rama: su efecto se nota en la siguiente instrucción.
    if (irqReady_ && !prevIrqReady_) irqReady_ = false;
    const u16 from = pc;
    const u16 to = static_cast<u16>(from + offset);
    read(from);                                                        // lectura falsa
    if (to >> 8 != from >> 8) read(static_cast<u16>((from & 0xFF00) | (to & 0xFF)));
    pc = to;
}

// JMP ($FFxx): el byte alto se lee en la misma página (bug de la 6502).
void Cpu::jumpInd() {
    const u16 ptr = addrAbs();
    const u16 lo = read(ptr);
    const u16 hi = read(static_cast<u16>((ptr & 0xFF00) | static_cast<u8>(ptr + 1)));
    pc = static_cast<u16>(lo | (hi << 8));
}

// JSR empuja la dirección del último byte del opcode; RTS suma 1 al recuperar.
void Cpu::jsr() {
    const u16 lo = read(pc++);
    read(static_cast<u16>(0x0100 + s));      // lectura falsa en la página de pila
    const u16 ret = pc;                       // pc apunta al byte alto: es la dirección a empujar
    push(static_cast<u8>(ret >> 8));
    push(static_cast<u8>(ret & 0xFF));
    const u16 hi = read(pc++);
    pc = static_cast<u16>(lo | (hi << 8));
}

void Cpu::rts() {
    read(pc);                                            // lectura falsa del opcode siguiente
    read(static_cast<u16>(0x0100 + s));
    const u16 addr = pull16();
    read(static_cast<u16>(addr + 1));                    // lectura falsa en el destino
    pc = static_cast<u16>(addr + 1);
}

void Cpu::rti() {
    read(pc);
    read(static_cast<u16>(0x0100 + s));
    const u8 flags = pull();
    p = static_cast<u8>((flags & ~FlagB) | FlagU);       // B se ignora, U se mantiene en 1
    pc = pull16();
}

void Cpu::serialize(StateIO& sio) {
    sio.io(pc); sio.io(a); sio.io(x); sio.io(y); sio.io(s); sio.io(p); sio.io(cycles); sio.io(jammed);
    sio.io(prevNmiLine_); sio.io(nmiPending_); sio.io(prevNmiPending_); sio.io(irqReady_); sio.io(prevIrqReady_);
}

} // namespace nes
