<!-- pensar: 0 -->
# Encargo: terminar la CPU

Lee `src/core/cpu.h`, `src/core/cpu_private.inc` y `src/core/cpu.cpp`. La parte A ya está casi toda hecha en `cpu.cpp`: solo comprueba el .inc y completa lo que falte. Lo principal es la parte B. Razona poco: el diseño ya está decidido aquí. Donde hay código, cópialo.

## A. Correcciones en `cpu.cpp` (con Edit)

1. `reset()`: son 7 ciclos. Agrega dos `read(pc);` al principio y cambia las tres lecturas de pila por `for (int i = 0; i < 3; ++i) { read(pc); --s; }`.
2. `interrupt()`: hoy puede perder una NMI. El vector se decide una vez: `const bool nmi = nmiPending_; if (nmi) nmiPending_ = false; const u16 vec = nmi ? 0xFFFA : 0xFFFE;` justo después de empujar PCL. Borra la línea `if (nmiPending_) nmiPending_ = false;` del final.
3. Borra `shiftL`, `shiftR`, `rorReg`, `rolMem`, `rorMem`, `addrAcc` y `jumpAbs` (también del .inc). En su lugar, cuatro funciones puras con banderas:
```cpp
u8 Cpu::asl(u8 v) { const u8 r = static_cast<u8>(v << 1); setC(v & 0x80); setNZ(r); return r; }
u8 Cpu::lsr(u8 v) { const u8 r = v >> 1; setC(v & 1); setNZ(r); return r; }
u8 Cpu::rol(u8 v) { const u8 r = static_cast<u8>((v << 1) | (p & FlagC)); setC(v & 0x80); setNZ(r); return r; }
u8 Cpu::ror(u8 v) { const u8 r = static_cast<u8>((v >> 1) | ((p & FlagC) << 7)); setC(v & 1); setNZ(r); return r; }
void Cpu::setC(bool c) { p = static_cast<u8>(c ? (p | FlagC) : (p & ~FlagC)); }
```
4. `addrAbsX`, `addrAbsY` y `addrIdY`: la condición es `mode != rd`, no `mode == wr` (también las rmw leen siempre).
5. Comprueba que existan `jsr`, `rts` y `rti` según: JSR: `lo = read(pc++)`, `read(0x100|s)`, push16(pc), `hi = read(pc)`, pc = hi:lo. RTS: `read(pc)`, `read(0x100|s)`, `pc = pull16()`, `read(pc)`, pc++. RTI: `read(pc)`, `read(0x100|s)`, `p = (pull() & ~FlagB) | FlagU`, `pc = pull16()`.

## B. `cpu_execute.cpp` (nuevo, unas 200 líneas). No expliques nada: escribe el archivo directamente.

Aprovecha la regularidad del 6502: `opcode = aaabbbcc`.

```cpp
void Cpu::execute(u8 op) {
    const int aaa = op >> 5, bbb = (op >> 2) & 7, cc = op & 3;
    if (cc == 1 && op != 0x89) { group1(aaa, bbb); return; }   // ORA AND EOR ADC STA LDA CMP SBC
    switch (op) { ...todo lo demás... }
}
```

`group1(aaa, bbb)`: modo por bbb: 0 (zp,X), 1 zp, 2 inmediato, 3 abs, 4 (zp),Y, 5 zp,X, 6 abs,Y, 7 abs,X. Si aaa == 4 (STA) calcula la dirección con `wr` y escribe `a`; si no, con `rd`, lee, y según aaa: 0 ORA, 1 AND, 2 EOR, 3 ADC, 5 LDA, 6 CMP, 7 SBC.

Agrega `u16 address(int bbb, int mode)` para esos ocho modos y reutilízala en los casos no oficiales cc == 3.

Plantilla para leer-modificar-escribir (declárala en el .inc y defínela en el .cpp):
```cpp
template <class F> void modify(u16 addr, F f) { u8 v = read(addr); write(addr, v); v = f(v); write(addr, v); }
```

En el `switch`:

- RMW oficiales: ASL 0A(acum: `read(pc); a = asl(a);`) 06 16 0E 1E; ROL 2A 26 36 2E 3E; LSR 4A 46 56 4E 5E; ROR 6A 66 76 6E 7E; DEC C6 D6 CE DE; INC E6 F6 EE FE. Los terminados en 6 con bbb 5 usan zp,X; los E con bbb 7 usan abs,X con `rmw`.
- LDX A2 A6 B6(zp,Y) AE BE(abs,Y rd). LDY A0 A4 B4(zp,X) AC BC(abs,X rd). STX 86 96(zp,Y) 8E. STY 84 94(zp,X) 8C. CPX E0 E4 EC. CPY C0 C4 CC. BIT 24 2C (N y V de los bits 7 y 6 de la memoria, Z de a & m).
- Saltos: 10 BPL, 30 BMI, 50 BVC, 70 BVS, 90 BCC, B0 BCS, D0 BNE, F0 BEQ con `branch(cond)`. JMP 4C 6C, JSR 20, RTS 60, RTI 40, BRK 00 (`interrupt(true)`).
- De un byte, todas con `read(pc)` primero: CLC 18, SEC 38, CLI 58, SEI 78, CLV B8, CLD D8, SED F8, TAX AA, TXA 8A, TAY A8, TYA 98, TSX BA, TXS 9A (sin banderas), INX E8, INY C8, DEX CA, DEY 88, NOP EA 1A 3A 5A 7A DA FA. PHA 48, PHP 08 (`p | FlagU | FlagB`); PLA 68 y PLP 28: `read(pc)`, `read(0x100|s)`, `pull()`.
- NOP con lectura: 80 82 89 C2 E2 inmediato; 04 44 64 zp; 14 34 54 74 D4 F4 zp,X; 0C abs; 1C 3C 5C 7C DC FC abs,X rd.
- KIL 02 12 22 32 42 52 62 72 92 B2 D2 F2: `jammed = true`.
- cc == 3 (no oficiales). Los especiales primero: 0B 2B ANC (a &= imm; NZ; C = N); 4B ALR (a &= imm; a = lsr(a)); 6B ARR (`a = ((a & imm) >> 1) | (C << 7)`; NZ; C = bit 6; V = bit 6 ^ bit 5); 8B ANE (`a = (a | 0xEE) & x & imm`); AB LXA (`a = x = imm`); CB AXS (`t = (a & x) - imm`; C = (a & x) >= imm; x = t; NZ de x); EB SBC inmediato; BB LAS (abs,Y rd: `a = x = s = m & s`); 9F y 93 SHA, 9B TAS, 9E SHX, 9C SHY.
  - Los regulares: aaa 0 SLO (`m = asl(m); a |= m`), 1 RLA (`rol`, `a &= m`), 2 SRE (`lsr`, `a ^= m`), 3 RRA (`ror`, `adc(m)`), 6 DCP (`m--`, `cmp(a, m)`), 7 ISC (`m++`, `sbc(m)`): `modify(address(bbb, rmw), ...)` con bbb 0, 1, 3, 4, 5, 6, 7; ponlos en el `default` del switch, no caso por caso.
  - SAX 83(zp,X) 87 zp 8F abs 97 zp,Y: escribe `a & x`. LAX A3 A7 AF B3((zp),Y rd) B7 zp,Y BF(abs,Y rd): `a = x = m`.
- SHA/SHX/SHY/TAS comparten:
```cpp
void Cpu::storeHigh(u16 base, u8 index, u8 reg) {
    u16 addr = static_cast<u16>(base + index);
    read(static_cast<u16>((base & 0xFF00) | (addr & 0xFF)));
    const u8 v = static_cast<u8>(reg & ((base >> 8) + 1));
    if ((addr >> 8) != (base >> 8)) addr = static_cast<u16>((addr & 0xFF) | (v << 8));
    write(addr, v);
}
```
  9C: `storeHigh(addrAbs(), x, y)`; 9E: `storeHigh(addrAbs(), y, x)`; 9F: `storeHigh(addrAbs(), y, a & x)`; 9B: `s = a & x; storeHigh(addrAbs(), y, s)`; 93: base de los dos bytes en página cero, `storeHigh(base, y, a & x)`.

Ojo: los argumentos de una función en C++ no tienen orden de evaluación garantizado. No pongas dos `read` en la misma expresión.
