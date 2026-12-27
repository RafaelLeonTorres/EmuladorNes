<!-- pensar: 0 -->
# Encargo: crear `src/core/mappers_extra.cpp` (mappers 71, 206 y 69)

Lee SOLO `src/core/mapper.h` y `src/core/mappers.cpp` (de ejemplo de estilo). No abras nada más. NO cambies ningún archivo existente. Crea el archivo con un solo Write, menos de 250 líneas. Comentarios en español, solo donde el hardware sorprenda. Sin avisos con /W4 (usa static_cast<u8>, <u16> o <u32> cuando haga falta).

`namespace nes`, las clases en un namespace anónimo, y al final:

`std::unique_ptr<Mapper> makeExtraMapper(CartData data)`: según `data.mapper`, 69 -> Fme7, 71 -> Camerica, 206 -> Namco108; cualquier otro número -> nullptr.

Cada clase hereda de `Mapper` (`using Mapper::Mapper;`), implementa `readPrg` y `writeRegister`, y `serialize` (primero `Mapper::serialize(s)`, luego `s.io(...)` de CADA registro propio).
`prgAt(banco, tamaño, addr)` ya hace el módulo. `chrOffset(addr)` devuelve la posición en bytes dentro de cart.chr (la base hace el módulo).

## 71 (Camerica)
- $8000-$BFFF: banco de 16 KB seleccionable (arranca en 0). $C000-$FFFF: el último.
- writeRegister: si addr >= 0xC000, banco = value & 0x0F. Si addr está entre 0x9000 y 0x9FFF, mirroring_ = (value & 0x10) ? Mirroring::SingleHigh : Mirroring::SingleLow. Otras direcciones: nada.

## 206 (Namco 108)
- writeRegister solo atiende $8000-$9FFF: dirección par -> sel = value & 7; impar -> reg[sel] = value. reg son 8 bytes a cero.
- PRG en bancos de 8 KB: $8000 = reg[6] & 0x0F, $A000 = reg[7] & 0x0F, $C000 = penúltimo, $E000 = último.
- chrOffset:
  - addr < 0x0800: (reg[0] & 0x3E) * 1024 + addr
  - addr < 0x1000: (reg[1] & 0x3E) * 1024 + (addr - 0x0800)
  - si no: (reg[2 + ((addr - 0x1000) >> 10)] & 0x3F) * 1024 + (addr & 0x03FF)
- No tiene IRQ; el mirroring es el de la cabecera.

## 69 (Sunsoft FME-7)
writeRegister: addr $8000-$9FFF -> command = value & 0x0F. addr $A000-$BFFF -> aplica value al comando. $C000-$FFFF (sonido) se ignora.
- comandos 0 a 7: banco CHR de 1 KB de la ranura 0 a 7.
- 8: lo que hay en $6000-$7FFF. bits 0-5 banco de 8 KB; bit 6: 1 = RAM, 0 = ROM; bit 7: RAM habilitada.
- 9, 10, 11: bancos de PRG de 8 KB en $8000, $A000 y $C000 (value & 0x3F). $E000 es siempre el último.
- 12: mirroring según value & 3: 0 Vertical, 1 Horizontal, 2 SingleLow, 3 SingleHigh.
- 13: control de IRQ: bit 0 = IRQ habilitada, bit 7 = contador en marcha. Escribirlo apaga la IRQ pendiente.
- 14: byte bajo del contador (u16). 15: byte alto.

Para $6000-$7FFF sobrescribe `u8 cpuRead(u16 addr, u8 openBus)` y `void cpuWrite(u16 addr, u8 value)` (lo de fuera de ese rango se delega en `Mapper::cpuRead` / `Mapper::cpuWrite`):
- leer: si el bit 6 es 0 -> `prgAt(sel6 & 0x3F, 8192, addr)`. Si es RAM y el bit 7 es 0 -> openBus. Si no -> `cart.prgRam[(addr - 0x6000) % cart.prgRam.size()]`.
- escribir: solo en RAM con los bits 6 y 7 a 1.

IRQ: `bool needsCpuClock() const override { return true; }`. En `void cpuClock() override`: si el contador está en marcha, réstale 1; si ANTES de restar valía 0 (pasa a 0xFFFF) y la IRQ está habilitada, pendiente = true. `bool irq() const override { return pendiente; }`.

Termina con un reporte de menos de 10 líneas.
