<!-- pensar: 3000 -->
# Encargo: MMC3 y correcciones del cartucho

Lee `src/core/mapper.h` y mira `src/core/mappers.cpp` como ejemplo de estilo. `cartridge.cpp` y `mappers.cpp` ya están escritos y revisados. Razona poco.

## 1. Correcciones con Edit

- `cartridge.cpp`, NES 2.0: los nibbles del byte 9 son los bits 8-11 del número de bancos: `prgBytes = ((b9 & 15) << 8 | file[4]) * 16384` y `chrBytes = ((b9 >> 4) << 8 | file[5]) * 8192`. La forma exponente usa `expBytes(file[4])` para PRG y `expBytes(file[5])` para CHR, no el byte 9.
- `mappers.cpp`, MMC1, modo PRG 3: el banco fijo de $C000 es el último de la mitad de 256 KB elegida: si PRG es de 512 KB, `half + 15`; si no, `banks - 1`.
- `mappers.cpp`, MMC1, CHR de 8 KB: es `(chr0_ & 0x1E) * 4096 + addr`, no `* 8192`.

## 2. `src/core/mmc3.cpp` (nuevo): mapper 4

- $8000 par: `select` (bits 0-2 registro, bit 6 modo PRG, bit 7 inversión CHR). $8000 impar: `regs[select & 7] = valor`.
- $A000 par: bit 0: 0 Vertical, 1 Horizontal (no cambia si FourScreen). $A000 impar: bit 7 activa la PRG-RAM, bit 6 la protege contra escritura. Arranca en 0x80. Desactivada lee openBus.
- $C000 par: `latch`. $C000 impar: `counter = 0; reload = true`. $E000 par: IRQ desactivada y `irq_ = false`. $E000 impar: IRQ activada.
- PRG en bancos de 8 KB. Modo 0: $8000 = R6, $A000 = R7, $C000 = penúltimo, $E000 = último. Modo 1: se intercambian $8000 y $C000. R6 y R7 con & 0x3F.
- CHR en bancos de 1 KB. Sin inversión: $0000 = R0 & 0xFE, $0400 = R0 | 1, $0800 = R1 & 0xFE, $0C00 = R1 | 1, $1000-$1C00 = R2-R5. Con inversión: dirección XOR 0x1000. Debe funcionar igual con CHR-RAM.
- IRQ en `ppuAddress(addr, dot)`: A12 = addr & 0x1000.
  ```
  if (addr & 0x1000) {
    if (!a12High_ && dot - lowSince_ >= 9) clockCounter();
    a12High_ = true;
  } else if (a12High_) { a12High_ = false; lowSince_ = dot; }
  ```
  `clockCounter()`: si `counter == 0 || reload` → `counter = latch`; si no `counter--`; `reload = false`; si `counter == 0 && enabled` → `irq_ = true`.
- `irq()` devuelve `irq_`. `reset()` no borra los bancos. Valores iniciales: regs = {0,2,4,5,6,7,0,1}.

Se probará con mmc3_test_2 y con Mega Man 4 (512 KB de PRG, CHR-RAM), además de las pruebas multicartucho de blargg (MMC1).
