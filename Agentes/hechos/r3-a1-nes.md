<!-- pensar: 0 -->
# Encargo: la consola completa

Lee `src/core/nes.h`, `cpu.h`, `ppu.h`, `apu.h`, `mapper.h`, `resampler.h` y `common.h` (todos en `src/core/`). Escribe `src/core/nes.cpp`.

## Reloj

- `beforeAccess()`: `cycle_++`, `ppu.tick()` dos veces, `apu.tick()`, `audio.push(apu.output())`.
- `afterAccess()`: `ppu.tick()` una vez.
- `write(addr, v)`: beforeAccess, `openBus_ = v`, busWrite, afterAccess.
- `read(addr)`: si no está `inDma_` y hay `oamDmaPending_` o `apu.dmcRequest()`, llama a `runDma(addr)`. Después: beforeAccess, `v = busRead(addr)`, `openBus_ = v`, afterAccess, devuelve v.

## DMA: `runDma(haltedAddr)`

Un ciclo es "get" (puede leer) si `cycle_` es par ANTES de llamar a `beforeAccess` de ese ciclo; si es impar es "put". Cada ciclo del DMA es beforeAccess + acceso + afterAccess. Mientras la CPU está detenida, los ciclos sin acceso repiten la lectura de `haltedAddr` (con sus efectos: importa para $2007 y $4016), salvo cuando haltedAddr es $4016 o $4017: ahí solo se repite una vez.

```
inDma_ = true;
ciclo de detención: lectura repetida de haltedAddr
bool oam = oamDmaPending_; int oamPos = 0 (cuenta 512 pasos); u8 oamByte
bool dmcActive = apu.dmcRequest(); int dmcWait = dmcActive ? 1 : 0   // ciclo "dummy" del DMC
while (oam || dmcActive) {
  const bool get = (cycle_ & 1) == 0;
  if (dmcActive && dmcWait == 0 && get) { lee apu.dmcAddress() y apu.dmcDeliver(v); dmcActive = false; }
  else if (oam && get && (oamPos & 1) == 0) { oamByte = lee (página << 8 | oamPos / 2); oamPos++; }
  else if (oam && !get && (oamPos & 1) == 1) { escribe oamByte en $2004; oamPos++; if (oamPos == 512) { oam = false; oamDmaPending_ = false; } }
  else lectura repetida de haltedAddr;
  if (dmcWait > 0) dmcWait--;
  if (!dmcActive && apu.dmcRequest()) { dmcActive = true; dmcWait = 2; }   // aparece durante la copia: detención + dummy
}
inDma_ = false;
```
Todas las lecturas actualizan `openBus_`, menos la lectura repetida de $4016/$4017.

## Mapa de memoria

- $0000-$1FFF RAM (& 0x7FF). $2000-$3FFF PPU.
- Lectura $4015: `apu.readStatus() | (openBus_ & 0x20)`; no cambia `openBus_` (haz que `read` lo respete). $4016/$4017: `(openBus_ & 0xE0) | bit`. Con strobe activo el bit es el botón A; si no, el bit bajo del registro, que se desplaza metiendo un 1 por arriba. Otras $4000-$401F: `openBus_`.
- Escritura $4014: `oamDmaPage_`, `oamDmaPending_ = true`. $4016: bit 0 strobe; mientras está en 1, `shift_` se recarga con `buttons_`. $4000-$4013, $4015, $4017: APU. $4020 en adelante: mapper (lectura con `openBus_`).
- `peek`: RAM; $6000+ con `mapper->cpuRead(addr, 0)`; lo demás 0. Sin juego, 0. (`mapper` es puntero: desde un método const se puede llamar.)

## Lo demás

- `Nes()` : `cpu(*this)`.
- `load`: `loadCartridge`; si falla devuelve false y conserva el juego anterior. Si va bien, reemplaza `mapper`, conecta la PPU, calcula el CRC32 del archivo en `romCrc_` y llama a `powerOn`.
- `powerOn`: RAM a 0, `ppu.powerOn`, `apu.powerOn`, `audio.clear`, DMA y controles limpios, `cycle_ = 0`, `mapper->reset()`, y al final `cpu.powerOn()` (que ya usa el bus).
- `reset`: `ppu.reset`, `apu.reset`, `mapper->reset()`, DMA limpio, `cpu.reset()`.
- `setButtons`: guarda; además descarta izquierda+derecha y arriba+abajo a la vez (quita las dos), porque el mando real no lo permite.
- `runFrame`: `const u64 f = ppu.frameCount; while (ppu.frameCount == f) cpu.step();` con un tope de 200 000 pasos por seguridad.
- Estados: cabecera u32 `0x3153454E`, u32 versión 1, `romCrc_`; después `serialize` de todo (CPU, PPU, APU, mapper y lo privado de Nes, menos `buttons_`, `romCrc_` y el audio).
- `loadState`: comprueba cabecera, versión y CRC. Antes de aplicar guarda una copia con `saveState()`; si la carga falla o sobran bytes, restaura la copia y devuelve false.

Se probará con cpu_interrupts_v2, sprdma_and_dmc_dma, dmc_dma_during_read4, read_joy3 y Mega Man 4.
