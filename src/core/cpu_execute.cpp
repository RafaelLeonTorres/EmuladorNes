// Cpu 2A03: decodificación de los 256 opcodes (oficiales y no oficiales).
#include "cpu.h"

namespace nes {

template <class F> void Cpu::modify(u16 addr, F f) { u8 v = read(addr); write(addr, v); v = f(v); write(addr, v); }

// Los ocho modos regulares, indexados por bbb.
u16 Cpu::address(int bbb, int mode) {
    switch (bbb) {
        case 0: return addrIdX();
        case 1: return addrZp();
        case 2: return addrImm();
        case 3: return addrAbs();
        case 4: return addrIdY(mode);
        case 5: return addrZpX();
        case 6: return addrAbsY(mode);
        default: return addrAbsX(mode);
    }
}

// ORA AND EOR ADC STA LDA CMP SBC: cc == 1, modo por bbb.
void Cpu::group1(int aaa, int bbb) {
    if (aaa == 4) { write(address(bbb, wr), a); return; }
    const u8 m = read(address(bbb, rd));
    switch (aaa) {
        case 0: a |= m; setNZ(a); break;                       // ORA
        case 1: a &= m; setNZ(a); break;                       // AND
        case 2: a ^= m; setNZ(a); break;                       // EOR
        case 3: adc(m); break;                                 // ADC
        case 5: a = m; setNZ(a); break;                        // LDA
        case 6: cmp(a, m); break;                              // CMP
        default: sbc(m); break;                                // SBC
    }
}

// SHA/SHX/SHY/TAS: el valor sale ANDado con (página alta + 1) y cambia de página.
void Cpu::storeHigh(u16 base, u8 index, u8 reg) {
    u16 addr = static_cast<u16>(base + index);
    read(static_cast<u16>((base & 0xFF00) | (addr & 0xFF)));
    const u8 v = static_cast<u8>(reg & ((base >> 8) + 1));
    if ((addr >> 8) != (base >> 8)) addr = static_cast<u16>((addr & 0xFF) | (v << 8));
    write(addr, v);
}

void Cpu::execute(u8 op) {
    const int aaa = op >> 5, bbb = (op >> 2) & 7, cc = op & 3;
    if (cc == 1 && op != 0x89) { group1(aaa, bbb); return; }   // ORA AND EOR ADC STA LDA CMP SBC

    switch (op) {
        // --- RMW oficiales ---
        case 0x0A: read(pc); a = asl(a); break;
        case 0x06: modify(addrZp(), [this](u8 v) { return asl(v); }); break;
        case 0x16: modify(addrZpX(), [this](u8 v) { return asl(v); }); break;
        case 0x0E: modify(addrAbs(), [this](u8 v) { return asl(v); }); break;
        case 0x1E: modify(addrAbsX(rmw), [this](u8 v) { return asl(v); }); break;
        case 0x2A: read(pc); a = rol(a); break;
        case 0x26: modify(addrZp(), [this](u8 v) { return rol(v); }); break;
        case 0x36: modify(addrZpX(), [this](u8 v) { return rol(v); }); break;
        case 0x2E: modify(addrAbs(), [this](u8 v) { return rol(v); }); break;
        case 0x3E: modify(addrAbsX(rmw), [this](u8 v) { return rol(v); }); break;
        case 0x4A: read(pc); a = lsr(a); break;
        case 0x46: modify(addrZp(), [this](u8 v) { return lsr(v); }); break;
        case 0x56: modify(addrZpX(), [this](u8 v) { return lsr(v); }); break;
        case 0x4E: modify(addrAbs(), [this](u8 v) { return lsr(v); }); break;
        case 0x5E: modify(addrAbsX(rmw), [this](u8 v) { return lsr(v); }); break;
        case 0x6A: read(pc); a = ror(a); break;
        case 0x66: modify(addrZp(), [this](u8 v) { return ror(v); }); break;
        case 0x76: modify(addrZpX(), [this](u8 v) { return ror(v); }); break;
        case 0x6E: modify(addrAbs(), [this](u8 v) { return ror(v); }); break;
        case 0x7E: modify(addrAbsX(rmw), [this](u8 v) { return ror(v); }); break;
        case 0xC6: modify(addrZp(), [this](u8 v) { const u8 r = static_cast<u8>(v - 1); setNZ(r); return r; }); break;
        case 0xD6: modify(addrZpX(), [this](u8 v) { const u8 r = static_cast<u8>(v - 1); setNZ(r); return r; }); break;
        case 0xCE: modify(addrAbs(), [this](u8 v) { const u8 r = static_cast<u8>(v - 1); setNZ(r); return r; }); break;
        case 0xDE: modify(addrAbsX(rmw), [this](u8 v) { const u8 r = static_cast<u8>(v - 1); setNZ(r); return r; }); break;
        case 0xE6: modify(addrZp(), [this](u8 v) { const u8 r = static_cast<u8>(v + 1); setNZ(r); return r; }); break;
        case 0xF6: modify(addrZpX(), [this](u8 v) { const u8 r = static_cast<u8>(v + 1); setNZ(r); return r; }); break;
        case 0xEE: modify(addrAbs(), [this](u8 v) { const u8 r = static_cast<u8>(v + 1); setNZ(r); return r; }); break;
        case 0xFE: modify(addrAbsX(rmw), [this](u8 v) { const u8 r = static_cast<u8>(v + 1); setNZ(r); return r; }); break;

        // --- Carga / almacenamiento de índices ---
        case 0xA2: x = read(pc++); setNZ(x); break;                     // LDX inmediato
        case 0xA6: x = read(addrZp()); setNZ(x); break;
        case 0xB6: x = read(addrZpY()); setNZ(x); break;
        case 0xAE: x = read(addrAbs()); setNZ(x); break;
        case 0xBE: x = read(addrAbsY(rd)); setNZ(x); break;
        case 0xA0: y = read(pc++); setNZ(y); break;                     // LDY inmediato
        case 0xA4: y = read(addrZp()); setNZ(y); break;
        case 0xB4: y = read(addrZpX()); setNZ(y); break;
        case 0xAC: y = read(addrAbs()); setNZ(y); break;
        case 0xBC: y = read(addrAbsX(rd)); setNZ(y); break;
        case 0x86: write(addrZp(), x); break;                           // STX
        case 0x96: write(addrZpY(), x); break;
        case 0x8E: write(addrAbs(), x); break;
        case 0x84: write(addrZp(), y); break;                           // STY
        case 0x94: write(addrZpX(), y); break;
        case 0x8C: write(addrAbs(), y); break;
        case 0xE0: cmp(x, read(pc++)); break;                           // CPX
        case 0xE4: cmp(x, read(addrZp())); break;
        case 0xEC: cmp(x, read(addrAbs())); break;
        case 0xC0: cmp(y, read(pc++)); break;                           // CPY
        case 0xC4: cmp(y, read(addrZp())); break;
        case 0xCC: cmp(y, read(addrAbs())); break;
        case 0x24: { const u8 m = read(addrZp());                                      // BIT
            p = static_cast<u8>((p & ~(FlagN | FlagV | FlagZ)) | (m & (FlagN | FlagV)) | ((a & m) ? 0 : FlagZ));
            break; }
        case 0x2C: { const u8 m = read(addrAbs());
            p = static_cast<u8>((p & ~(FlagN | FlagV | FlagZ)) | (m & (FlagN | FlagV)) | ((a & m) ? 0 : FlagZ));
            break; }

        // --- Saltos ---
        case 0x10: branch(!(p & FlagN)); break;                         // BPL
        case 0x30: branch(p & FlagN); break;                            // BMI
        case 0x50: branch(!(p & FlagV)); break;                         // BVC
        case 0x70: branch(p & FlagV); break;                            // BVS
        case 0x90: branch(!(p & FlagC)); break;                         // BCC
        case 0xB0: branch(p & FlagC); break;                            // BCS
        case 0xD0: branch(!(p & FlagZ)); break;                         // BNE
        case 0xF0: branch(p & FlagZ); break;                            // BEQ
        case 0x4C: pc = addrAbs(); break;                               // JMP
        case 0x6C: jumpInd(); break;                                    // JMP indirecto
        case 0x20: jsr(); break;
        case 0x60: rts(); break;
        case 0x40: rti(); break;
        case 0x00: interrupt(true); break;                              // BRK

        // --- De un byte (todas pagan la lectura falsa del opcode siguiente) ---
        case 0x18: read(pc); p &= ~FlagC; break;                        // CLC
        case 0x38: read(pc); p |= FlagC; break;                         // SEC
        case 0x58: read(pc); p &= ~FlagI; break;                        // CLI
        case 0x78: read(pc); p |= FlagI; break;                         // SEI
        case 0xB8: read(pc); p &= ~FlagV; break;                        // CLV
        case 0xD8: read(pc); p &= ~FlagD; break;                        // CLD (FlagD nunca afecta a ADC/SBC)
        case 0xF8: read(pc); p |= FlagD; break;                         // SED
        case 0xAA: read(pc); x = a; setNZ(x); break;                    // TAX
        case 0x8A: read(pc); a = x; setNZ(a); break;                    // TXA
        case 0xA8: read(pc); y = a; setNZ(y); break;                    // TAY
        case 0x98: read(pc); a = y; setNZ(a); break;                    // TYA
        case 0xBA: read(pc); x = s; setNZ(x); break;                    // TSX
        case 0x9A: read(pc); s = x; break;                              // TXS
        case 0xE8: read(pc); x = static_cast<u8>(x + 1); setNZ(x); break;   // INX
        case 0xC8: read(pc); y = static_cast<u8>(y + 1); setNZ(y); break;   // INY
        case 0xCA: read(pc); x = static_cast<u8>(x - 1); setNZ(x); break;   // DEX
        case 0x88: read(pc); y = static_cast<u8>(y - 1); setNZ(y); break;   // DEY
        case 0xEA: case 0x1A: case 0x3A: case 0x5A: case 0x7A: case 0xDA: case 0xFA:
            read(pc); break;                                            // NOP
        case 0x48: read(pc); push(a); break;                            // PHA
        case 0x08: read(pc); push(static_cast<u8>(p | FlagU | FlagB)); break;   // PHP
        case 0x68: read(pc); read(static_cast<u16>(0x0100 + s)); a = pull(); setNZ(a); break;   // PLA
        case 0x28: { read(pc); read(static_cast<u16>(0x0100 + s));       // PLP
            p = static_cast<u8>((pull() & ~FlagB) | FlagU);
            break; }

        // --- NOP con lectura ---
        case 0x80: case 0x82: case 0x89: case 0xC2: case 0xE2: read(pc++); break;
        case 0x04: case 0x44: case 0x64: read(addrZp()); break;
        case 0x14: case 0x34: case 0x54: case 0x74: case 0xD4: case 0xF4: read(addrZpX()); break;
        case 0x0C: read(addrAbs()); break;
        case 0x1C: case 0x3C: case 0x5C: case 0x7C: case 0xDC: case 0xFC: read(addrAbsX(rd)); break;

        // --- KIL ---
        case 0x02: case 0x12: case 0x22: case 0x32: case 0x42: case 0x52:
        case 0x62: case 0x72: case 0x92: case 0xB2: case 0xD2: case 0xF2:
            jammed = true; break;

        // --- No oficiales cc == 3 con comportamiento propio ---
        case 0x0B: case 0x2B: {                                        // ANC: AND inmediato y C = N
            a &= read(pc++); setNZ(a); setC(p & FlagN); break; }
        case 0x4B: { const u8 t = static_cast<u8>(a & read(pc++)); a = lsr(t); break; }   // ALR
        case 0x6B: {                                                   // ARR
            const u32 t = static_cast<u32>((a & read(pc++)) >> 1) | ((p & FlagC) << 7);
            a = static_cast<u8>(t);
            setNZ(a);
            p = static_cast<u8>((p & ~(FlagC | FlagV)) | (t & 0x40 ? FlagC : 0) | (((t >> 6) ^ (t >> 5)) & 1 ? FlagV : 0));
            break; }
        case 0x8B: { const u8 imm = read(pc++); a = static_cast<u8>((a | 0xEE) & x & imm); setNZ(a); break; }   // ANE
        case 0xAB: a = x = read(pc++); setNZ(a); break;                // LXA
        case 0xCB: {                                                   // AXS
            const u32 t = static_cast<u32>(a & x) - read(pc++);
            setC(t < 0x100);
            x = static_cast<u8>(t);
            setNZ(x);
            break; }
        case 0xEB: sbc(read(pc++)); break;                             // SBC inmediato (SBC con cc == 3)
        case 0xBB: { const u8 m = read(addrAbsY(rd)); a = x = s = static_cast<u8>(m & s); setNZ(a); break; }   // LAS
        case 0x9C: storeHigh(addrAbs(), x, y); break;                  // SHY
        case 0x9E: storeHigh(addrAbs(), y, x); break;                  // SHX
        case 0x9F: { const u8 r = static_cast<u8>(a & x); storeHigh(addrAbs(), y, r); break; }                // SHA
        case 0x9B: s = static_cast<u8>(a & x); storeHigh(addrAbs(), y, s); break;                            // TAS
        case 0x93: {                                                   // SHA con puntero en página cero
            const u16 dir = read(pc++);
            const u16 lo = read(dir);
            const u16 hi = read(static_cast<u8>(dir + 1));
            const u8 r = static_cast<u8>(a & x);
            storeHigh(static_cast<u16>(lo | (hi << 8)), y, r);
            break; }

        // SAX y LAX usan Y donde los demás usan X.
        case 0x97: write(addrZpY(), static_cast<u8>(a & x)); break;
        case 0xB7: a = x = read(addrZpY()); setNZ(a); break;
        case 0xBF: a = x = read(addrAbsY(rd)); setNZ(a); break;

        default: {
            // Regulares no oficiales cc == 3 en los siete modos de memoria.
            switch (aaa) {
                case 0: modify(address(bbb, rmw), [this](u8 m) { const u8 v = asl(m); a |= v; setNZ(a); return v; }); break;   // SLO
                case 1: modify(address(bbb, rmw), [this](u8 m) { const u8 v = rol(m); a &= v; setNZ(a); return v; }); break;    // RLA
                case 2: modify(address(bbb, rmw), [this](u8 m) { const u8 v = lsr(m); a ^= v; setNZ(a); return v; }); break;    // SRE
                case 3: modify(address(bbb, rmw), [this](u8 m) { const u8 v = ror(m); adc(v); return v; }); break;              // RRA
                case 4: write(address(bbb, wr), static_cast<u8>(a & x)); break;                                          // SAX
                case 5: a = x = read(address(bbb, rd)); setNZ(a); break;                                                 // LAX
                case 6: modify(address(bbb, rmw), [this](u8 m) { const u8 v = static_cast<u8>(m - 1); cmp(a, v); return v; }); break;   // DCP
                default: modify(address(bbb, rmw), [this](u8 m) { const u8 v = static_cast<u8>(m + 1); sbc(v); return v; }); break;     // ISC
            }
            break;
        }
    }
}

} // namespace nes
