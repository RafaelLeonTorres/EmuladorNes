<!-- pensar: 0 -->
# Encargo: crear `src/core/mmc2.cpp` (mappers 9 MMC2 y 10 MMC4)

Lee SOLO `src/core/mapper.h` y `src/core/mappers.cpp` (de ejemplo de estilo). No abras nada más. NO cambies ningún archivo existente. Crea el archivo con un solo Write, menos de 150 líneas. Comentarios en español, solo donde el hardware sorprenda. Sin avisos con /W4 (usa static_cast<u8> o <u32> cuando haga falta).

`namespace nes`. Una sola clase `Mmc2` para los dos (con un `bool mmc4_` que se fija en el constructor con `cart.mapper == 10`), en un namespace anónimo, y al final:

`std::unique_ptr<Mapper> makeMmc2(CartData data)`: si data.mapper es 9 o 10 devuelve la clase; si no, nullptr.

## writeRegister, según `addr & 0xF000`
- 0xA000: prg = value & 0x0F
- 0xB000: chr[0] = value & 0x1F  (mitad $0000 con pestillo FD)
- 0xC000: chr[1] = value & 0x1F  (mitad $0000 con pestillo FE)
- 0xD000: chr[2] = value & 0x1F  (mitad $1000 con FD)
- 0xE000: chr[3] = value & 0x1F  (mitad $1000 con FE)
- 0xF000: mirroring_ = (value & 1) ? Mirroring::Horizontal : Mirroring::Vertical
- 0x8000 y 0x9000: nada

## readPrg
- MMC2: $8000-$9FFF = prgAt(prg, 8192, addr). $A000-$FFFF = los tres últimos bancos de 8 KB en orden (prgBanks(8192) - 3, - 2 y - 1).
- MMC4: $8000-$BFFF = prgAt(prg, 16384, addr). $C000-$FFFF = prgAt(prgBanks(16384) - 1, 16384, addr).

## Pestillos y CHR
- latch[0] y latch[1] (uno por mitad). Valor 0 = FD, 1 = FE. Arrancan en 1.
- chrOffset(addr): half = (addr >> 12) & 1; devuelve chr[half * 2 + latch[half]] * 4096 + (addr & 0x0FFF).
- El pestillo cambia DESPUÉS de la lectura. Sobrescribe `u8 ppuRead(u16 addr)`:
  1. `const u8 value = Mapper::ppuRead(addr);`  (con el banco de antes)
  2. row = addr & 0x0FF8; half = (addr >> 12) & 1;
  3. si (row == 0x0FD8 || row == 0x0FE8) && (half == 1 || mmc4_ || (addr & 7) == 0): latch[half] = (row == 0x0FE8) ? 1 : 0;
  4. return value;
- Sobrescribe `u8 ppuPeek(u16 addr)`: `return Mapper::ppuRead(addr);`  (lee sin mover el pestillo)

## serialize
`Mapper::serialize(s); s.io(prg); s.io(chr); s.io(latch);` (mmc4_ no se guarda: sale de la cabecera).

Termina con un reporte de menos de 10 líneas.
