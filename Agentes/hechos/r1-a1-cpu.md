# Encargo: CPU 2A03

Lee `src/core/common.h` y `src/core/cpu.h`. Escribe tres archivos:

1. `src/core/cpu_private.inc`: ayudantes privados (pila, banderas, direccionamiento, operaciones).
2. `src/core/cpu.cpp`: todo menos `execute`.
3. `src/core/cpu_execute.cpp`: `Cpu::execute(u8 opcode)`, un `switch` con los 256 códigos, y las operaciones.

## Ciclos e interrupciones

- `read`/`write` privados: llaman al bus, `cycles++` y después `sampleInterrupts()`.
- `sampleInterrupts()`:
  ```
  prevNmiPending_ = nmiPending_;
  const bool line = bus_.nmiLine();
  if (line && !prevNmiLine_) nmiPending_ = true;
  prevNmiLine_ = line;
  prevIrqReady_ = irqReady_;
  irqReady_ = bus_.irqLine() && !(p & FlagI);
  ```
- `step()`: si `jammed`, hace `read(pc)` y sale. Si `prevNmiPending_ || prevIrqReady_`, llama a `interrupt(false)` y sale. Si no, `execute(read(pc++))`.
- `interrupt(false)`: `read(pc)`, `read(pc)`, push PCH, push PCL; luego, si `nmiPending_`, lo pone en false y usa el vector $FFFA; si no, $FFFE. Push de `(p | FlagU) & ~FlagB`, pone FlagI y lee el vector (byte bajo, byte alto). Son 7 ciclos. El vector se elige DESPUÉS de empujar PCL.
- `interrupt(true)` (BRK, llamado desde execute con el opcode ya leído): `read(pc++)`, push PCH, push PCL, elige el vector igual que arriba, push de `p | FlagU | FlagB`, pone FlagI y lee el vector.
- Al final de `interrupt` (los dos casos): `prevNmiPending_ = false; prevIrqReady_ = false;` para que la primera instrucción del manejador siempre se ejecute.
- `reset()`: 5 lecturas de `pc` (S baja 3 sin escribir en la pila) y 2 del vector $FFFC/$FFFD. 7 ciclos en total. Al terminar limpia `prevNmiPending_`, `nmiPending_`, `irqReady_` y `prevIrqReady_`.

## Direccionamiento (cada acceso es un ciclo real)

- Implícito y acumulador: opcode + `read(pc)` falso.
- Inmediato: `read(pc++)`. Zero page: dirección. zp,X / zp,Y: lee la dirección, lectura falsa en la dirección sin índice, y suma con vuelta en 8 bits.
- abs,X / abs,Y y (zp),Y: calcula base e indexada. LECTURAS: solo si cruza de página hacen una lectura falsa en `(base & 0xFF00) | (indexada & 0xFF)`. ESCRITURAS y lectura-modificación-escritura: hacen esa lectura falsa SIEMPRE.
- (zp,X): lee el puntero, lectura falsa en el puntero, suma X con vuelta en 8 bits y lee dos bytes con vuelta en página cero.
- (zp),Y: los dos bytes del puntero también dan la vuelta en página cero.
- JMP (ind): el byte alto se lee de la misma página (error del 6502).
- Lectura-modificación-escritura: lee, escribe el valor SIN cambiar, escribe el nuevo.
- Saltos condicionales: `read(pc++)`; si se toma: `if (irqReady_ && !prevIrqReady_) irqReady_ = false;`, luego `read(pc)` falso; si además cruza de página, otra lectura falsa en `(pc viejo & 0xFF00) | (destino & 0xFF)`.
- JSR: lee byte bajo, lectura falsa en `0x100|s`, push PCH, push PCL, lee byte alto. RTS: falsa `pc`, falsa `0x100|s`, pull, pull, falsa en la dirección obtenida, y pc = dirección + 1. RTI: falsa `pc`, falsa pila, pull P, pull PCL, pull PCH.
- PLA/PLP: falsa `pc`, falsa pila, pull. PHA/PHP: falsa `pc`, push. PHP empuja `p | FlagU | FlagB`. PLP y RTI ignoran B y dejan U en 1.
- CLI, SEI y PLP cambian I después de su último ciclo: así el efecto sobre la IRQ se retrasa una instrucción, como en el chip.

## Instrucciones

- Todas las oficiales. Sin modo decimal: la bandera D se guarda, pero ADC y SBC son siempre binarias.
- No oficiales: NOP de todos los tamaños (los que tienen dirección SÍ leen: 04 44 64 zp; 14 34 54 74 D4 F4 zpx; 0C abs; 1C 3C 5C 7C DC FC absx con ciclo de cruce; 80 82 89 C2 E2 inmediato; 1A 3A 5A 7A DA FA implícito), LAX, SAX, DCP, ISC, SLO, RLA, SRE, RRA, SBC EB, ANC (0B 2B), ALR 4B, ARR 6B, AXS CB.
- LXA AB: `a = x = operando`, banderas N y Z. ANE 8B: `a = (a | 0xEE) & x & operando`. LAS BB: `a = x = s = (leído & s)`.
- SHY 9C (abs,X con Y), SHX 9E (abs,Y con X), SHA 9F (abs,Y) y 93 ((zp),Y) con `a & x`, TAS 9B (abs,Y; antes `s = a & x`): `valor = registro & (byteAltoDeLaBase + 1)`. Siempre hacen la lectura falsa. Si cruza de página, el byte alto de la dirección donde se escribe se reemplaza por `valor`.
- KIL 02 12 22 32 42 52 62 72 92 B2 D2 F2: `jammed = true`.
- ARR: `a = ((a & operando) >> 1) | (C << 7)`; C = bit 6 de a; V = bit 6 XOR bit 5 de a; N y Z normales.
- AXS: `x = (a & x) - operando`, C como en CMP; N y Z normales.

`serialize`: guarda todos los registros públicos y los cinco campos privados de interrupción.

Se probará con nestest (registro línea por línea con ciclos), instr_test-v5, instr_timing, cpu_dummy_reads/writes y cpu_interrupts_v2.
