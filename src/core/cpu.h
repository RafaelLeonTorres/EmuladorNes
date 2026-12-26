// CPU 2A03 (6502 sin modo decimal), exacta por ciclo.
#pragma once
#include "common.h"

namespace nes {

// Cada llamada a read() o write() es exactamente UN ciclo de CPU.
class CpuBus {
public:
    virtual ~CpuBus() = default;
    virtual u8 read(u16 addr) = 0;
    virtual void write(u16 addr, u8 value) = 0;
    virtual bool nmiLine() const = 0;  // true = línea activa. La CPU detecta el flanco false -> true
    virtual bool irqLine() const = 0;  // true = línea activa (por nivel)
};

enum CpuFlag : u8 { FlagC = 0x01, FlagZ = 0x02, FlagI = 0x04, FlagD = 0x08, FlagB = 0x10, FlagU = 0x20, FlagV = 0x40, FlagN = 0x80 };

class Cpu {
public:
    explicit Cpu(CpuBus& bus) : bus_(bus) {}

    void powerOn();  // A=X=Y=0, S=0, P=FlagU|FlagI, cycles=0, borra interrupciones pendientes; después llama a reset()
    void reset();    // 7 ciclos (7 lecturas): S -= 3, I=1, jammed=false, PC = [$FFFC]
    void step();     // ejecuta una instrucción completa, o la secuencia de interrupción (7 ciclos) si hay una pendiente
    void serialize(StateIO& s);

    u16 pc = 0;
    u8 a = 0, x = 0, y = 0, s = 0;
    u8 p = FlagU | FlagI;  // FlagU siempre en 1 y FlagB siempre en 0 dentro de este registro
    u64 cycles = 0;        // ciclos desde powerOn
    bool jammed = false;   // true tras una instrucción KIL: step() solo consume 1 ciclo de lectura

private:
    // Acceso al bus + 1 ciclo + muestreo de interrupciones (ver encargo).
    u8 read(u16 addr);
    void write(u16 addr, u8 value);
    void sampleInterrupts();

    void interrupt(bool brk);
    void execute(u8 opcode);

    CpuBus& bus_;
    bool prevNmiLine_ = false;
    bool nmiPending_ = false, prevNmiPending_ = false;
    bool irqReady_ = false, prevIrqReady_ = false;

#include "cpu_private.inc"  // ayudantes privados que defina quien implementa cpu.cpp
};

} // namespace nes
