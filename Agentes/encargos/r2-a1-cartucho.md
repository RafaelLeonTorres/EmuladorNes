# Encargo: cartucho y mappers

Lee `src/core/common.h` y `src/core/mapper.h`. Escribe tres archivos:

## 1. `src/core/cartridge.cpp`

Implementa los métodos de la clase base `Mapper` y `loadCartridge`.

- `cpuRead`: $6000-$7FFF → `prgRam[(addr - 0x6000) % tamaño]`; $8000+ → `readPrg`; lo demás → `openBus`. `cpuWrite`: igual con `prgRam` y `writeRegister`; lo demás se ignora.
- `ppuRead`/`ppuWrite`: `cart.chr[chrOffset(addr & 0x1FFF) % cart.chr.size()]`; escribe solo si `chrIsRam`.
- `serialize`: `prgRam`; `chr` solo si `chrIsRam`; `mirroring_`.
- `loadCartridge`: cabecera de 16 bytes "NES\x1A".
  - Byte 4 = bancos PRG de 16 KB, byte 5 = bancos CHR de 8 KB. Byte 6: bit 0 vertical, bit 1 batería, bit 2 trainer de 512 bytes (se salta; se copia a prgRam en 0x1000), bit 3 cuatro pantallas, bits 4-7 mapper bajo. Byte 7: bits 4-7 mapper alto.
  - NES 2.0 si `(byte7 & 0x0C) == 0x08`: mapper bits 8-11 = byte 8 & 15, submapper = byte 8 >> 4, byte 9 amplía PRG (nibble bajo) y CHR (nibble alto); si un nibble es 15, usa la forma exponente-multiplicador: `2^(byte >> 2) * ((byte & 3) * 2 + 1)` bytes.
  - iNES antiguo con basura: si no es NES 2.0 y los bytes 12-15 no son todos 0, ignora el nibble alto del byte 7.
  - Archivo más corto que lo que promete la cabecera, PRG 0, tamaños absurdos (> 64 MB) o cabecera mala: `nullptr` y mensaje. Cuida el desbordamiento: calcula con u64. El archivo puede venir de cualquier parte: nunca leas fuera de él.
  - PRG que no sea múltiplo de 16 KB (posible con exponente): recházalo.
  - Sin CHR → 8 KB de CHR-RAM. `prgRam` = 8 KB (mapper 1 con submapper 0 y batería: 32 KB).
  - Prueba `makeBasicMapper` y luego `makeMmc3` (solo si mapper == 4). Si ninguno, error "Mapper N no compatible todavía".

## 2. `src/core/mappers.cpp`

Clases locales (en un namespace anónimo) y `makeBasicMapper`. Los cambios de estado de cada mapper van en `serialize` (llama primero a `Mapper::serialize`).

- 0 NROM: PRG de 16 KB repetido o de 32 KB.
- 2 UxROM: $8000 banco de 16 KB = valor; $C000 fijo al último.
- 3 CNROM: CHR de 8 KB = valor. PRG fijo.
- 7 AxROM: PRG de 32 KB = valor & 7; bit 4: SingleHigh si 1, SingleLow si 0.
- 11: PRG de 32 KB = valor & 3; CHR de 8 KB = valor >> 4. 66: PRG de 32 KB = (valor >> 4) & 3; CHR de 8 KB = valor & 3.
- 1 MMC1: registro de desplazamiento de 5 bits. Escribir con bit 7 = 1 lo reinicia y hace `control |= 0x0C`. En la quinta escritura guarda según la dirección: $8000 control, $A000 chr0, $C000 chr1, $E000 prg. Control: bits 0-1 mirroring (0 SingleLow, 1 SingleHigh, 2 Vertical, 3 Horizontal); bits 2-3 modo PRG (0 y 1: 32 KB con prg & 0xE; 2: primero fijo en $8000 y cambia $C000; 3: cambia $8000 y último fijo en $C000); bit 4 modo CHR (0: 8 KB con chr0 & 0x1E; 1: dos de 4 KB). Arranca con control = 0x0C. PRG de 512 KB (SUROM): chr0 bit 4 elige la mitad de 256 KB, también para los bancos "fijos". prg bit 4 = 1 desactiva la PRG-RAM (lee openBus). PRG-RAM de 32 KB: banco de 8 KB = (chr0 >> 2) & 3.
  - Ignora la segunda de dos escrituras en ciclos seguidos (las hacen INC y similares). `Mapper` no recibe ciclos, así que NO lo implementes; dilo en tu reporte como limitación.

Los juegos de los mappers 2, 3, 7, 11 y 66 no necesitan simular conflictos de bus.

## 3. `src/core/mmc3.cpp`: mapper 4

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
