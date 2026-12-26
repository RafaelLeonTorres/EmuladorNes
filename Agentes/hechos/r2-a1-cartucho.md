<!-- pensar: 0 -->
# Encargo: correcciones del cartucho

Lee `src/core/cartridge.cpp` y `src/core/mappers.cpp`. Están casi bien. Aplica SOLO estos cambios con Edit y termina. No reescribas nada más. Si un cambio ya está hecho, déjalo.

- `cartridge.cpp`, NES 2.0: los nibbles del byte 9 son los bits 8-11 del número de bancos: `prgBytes = static_cast<u64>((b9 & 15) << 8 | file[4]) * 16384;` y `chrBytes = static_cast<u64>((b9 >> 4) << 8 | file[5]) * 8192;`. La forma exponente usa `expBytes(file[4])` para PRG y `expBytes(file[5])` para CHR, no el byte 9.
- `mappers.cpp`, MMC1, modo PRG 3, $C000: `bank = cart.prg.size() == 524288 ? half + 15 : banks - 1;`
- `mappers.cpp`, MMC1, CHR de 8 KB: es `* 4096`, no `* 8192`.
- `mmc3.cpp`: en `chrOffset` borra `bank &= 0x3F;` (los bancos CHR usan los 8 bits). En `ppuAddress` cambia `>= 9` por `>= 10`. En `serialize` agrega `s.io(a12High_); s.io(lowSince_);`.
