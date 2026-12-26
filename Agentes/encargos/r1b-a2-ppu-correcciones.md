# Encargo: corregir la PPU (revisión del coordinador)

Lee `src/core/ppu.h`, `src/core/ppu_private.inc`, `src/core/ppu.cpp` y `src/core/ppu_render.cpp`. Corrige lo siguiente. Donde hay código, cópialo tal cual: está verificado. No agregues otras cosas y piensa poco: la solución ya está aquí.

Disposición de `v` y `t` (15 bits): `yyy NN YYYYY XXXXX` = fine Y en bits 12-14, nametable en 10-11, coarse Y en 5-9, coarse X en 0-4. Tu código usaba otra.

## A. `ppu.cpp` (usa Edit)

1. `writeScroll`: primera: `t_ = (t_ & ~0x001F) | (value >> 3); x_ = value & 7;`. Segunda: `t_ = (t_ & ~0x73E0) | ((value & 7) << 12) | ((value >> 3) << 5);`
2. Espejos de paleta. Agrega `static u8 paletteIndex(u16 addr) { u8 i = addr & 0x1F; return (i & 0x13) == 0x10 ? (i & 0x0F) : i; }` en el .inc y úsala en `readMem`, `writeMem` y `readVramData`. Quita la copia doble de `writeMem`.
3. `readVramData`, rama de paleta: `value = (palette_[paletteIndex(addr)] & ((mask_ & 1) ? 0x30 : 0x3F)) | (busPeek() & 0xC0);`
4. `readRegister`: borra la primera línea `busDrive(0, 0, 7)`: leer no borra el bus.
5. `writeOamData`: la condición es `(oamAddr_ & 3) == 2`, no `m_ == 2`.
6. `readOamData`: `value = (rendering_ && scanline < 240) ? oamBuffer_ : oam[oamAddr_];`
7. `pixelColor(u8 color)`: recibe un color 0-63 ya leído de la paleta. La tabla usa `base64[i]` para TODOS los i (no `i & 0x0F`, ni condición `i & 0x30`). Índice: `((mask_ & 0xE0) << 1) | (color & ((mask_ & 1) ? 0x30 : 0x3F))`. En `e`, rojo es el bit 0, verde el 1 y azul el 2.
8. Borra `updatePixelOutput`, `bgPix_` y `bgPalIdx_`.
9. En `ppu_private.inc` falta declarar `bool oddFrame_ = false;`. Agrega también: `u8 tilePatternLo_ = 0, tilePatternHi_ = 0; std::array<u8, 8> spriteLo_{}, spriteHi_{}, spriteAttr_{}, spriteX_{}; u8 spriteCount_ = 0;` y cambia los cuatro registros de desplazamiento a `u16`. Quita las declaraciones que ya no uses. Todo lo nuevo va en `powerOn` y `serialize`.

## B. `ppu_render.cpp` (reescríbelo completo con Write)

`incrementX` está bien. `incrementY`:
```cpp
if ((v_ & 0x7000) != 0x7000) { v_ += 0x1000; return; }
v_ &= 0x8FFF;
int y = (v_ >> 5) & 31;
if (y == 29) { y = 0; v_ ^= 0x0800; } else if (y == 31) y = 0; else y++;
v_ = static_cast<u16>((v_ & ~0x03E0) | (y << 5));
```
`loadTileRegisters`:
```cpp
shiftPatternLo_ = (shiftPatternLo_ & 0xFF00) | tilePatternLo_;
shiftPatternHi_ = (shiftPatternHi_ & 0xFF00) | tilePatternHi_;
shiftAttrLo_ = (shiftAttrLo_ & 0xFF00) | ((attrBits_ & 1) ? 0xFF : 0);
shiftAttrHi_ = (shiftAttrHi_ & 0xFF00) | ((attrBits_ & 2) ? 0xFF : 0);
```
Lectura de azulejos `fetchTile()`, llamada en los puntos 1-256 y 321-336, `switch ((dot - 1) & 7)`:
- 0: si `dot != 1 && dot != 321`, `loadTileRegisters()`; después `tileLatched_ = readMem(0x2000 | (v_ & 0x0FFF))`.
- 2: `a = readMem(0x23C0 | (v_ & 0x0C00) | ((v_ >> 4) & 0x38) | ((v_ >> 2) & 7)); attrBits_ = (a >> (((v_ >> 4) & 4) | (v_ & 2))) & 3;`
- 4: `tilePatternLo_ = readMem(((ctrl_ & 0x10) << 8) + tileLatched_ * 16 + ((v_ >> 12) & 7));`
- 6: igual con `+ 8`, en `tilePatternHi_`.
- 7: `incrementX(); if (dot == 256) incrementY();`

`evaluateSprites()`, llamada en puntos 1-256 solo en líneas 0-239:
```cpp
if (dot <= 64) { oamBuffer_ = 0xFF; if (!(dot & 1)) oam2_[(dot - 1) >> 1] = 0xFF; return; }
// aquí va, sin cambios, tu bloque actual desde "if (dot == 65)" hasta el final de la evaluación
if (dot == 256) spriteCountNext_ = oam2Pos_ >> 2;
```
`fetchSprites()`, llamada en puntos 257-320 (líneas 0-239 y 261):
```cpp
oamAddr_ = 0;
const int i = (dot - 257) >> 3, step = (dot - 257) & 7;
if (step == 0 || step == 2) { readMem(0x2000 | (v_ & 0x0FFF)); }
else if (step == 4 || step == 6) {
    const u8 tile = oam2_[i * 4 + 1], attr = oam2_[i * 4 + 2];
    const int h = (ctrl_ & 0x20) ? 16 : 8;
    int row = scanline - oam2_[i * 4];
    if (row < 0 || row >= h) row = 0;
    if (attr & 0x80) row = h - 1 - row;
    int addr;
    if (h == 16) addr = ((tile & 1) << 12) + (tile & 0xFE) * 16 + (row >= 8 ? 16 : 0) + (row & 7);
    else addr = ((ctrl_ & 8) << 9) + tile * 16 + row;
    u8 bits = readMem(static_cast<u16>(addr + (step == 6 ? 8 : 0)));
    if (attr & 0x40) { /* invierte el ORDEN de los 8 bits, no su valor (nada de ~) */ }
    (step == 4 ? spriteLo_ : spriteHi_)[i] = bits;
    spriteAttr_[i] = attr; spriteX_[i] = oam2_[i * 4 + 3];
}
if (dot == 320) { spriteCount_ = scanline == 261 ? 0 : spriteCountNext_; sprite0Line_ = scanline != 261 && sprite0Next_; }
```
`renderPixel()` (px = dot - 1), llamada en líneas 0-239, puntos 1-256, también con el dibujo apagado:
```cpp
u8 bg = 0, bgPal = 0, sp = 0, spAttr = 0; bool spZero = false;
if (rendering_) {
    if ((mask_ & 0x08) && (px >= 8 || (mask_ & 0x02))) {
        const u16 bit = 0x8000 >> x_;
        bg = ((shiftPatternLo_ & bit) ? 1 : 0) | ((shiftPatternHi_ & bit) ? 2 : 0);
        bgPal = ((shiftAttrLo_ & bit) ? 1 : 0) | ((shiftAttrHi_ & bit) ? 2 : 0);
    }
    if ((mask_ & 0x10) && (px >= 8 || (mask_ & 0x04)))
        for (int i = 0; i < spriteCount_; i++) {
            const int c = px - spriteX_[i];
            if (c < 0 || c > 7) continue;
            const u8 v = ((spriteLo_[i] >> (7 - c)) & 1) | (((spriteHi_[i] >> (7 - c)) & 1) << 1);
            if (v) { sp = v; spAttr = spriteAttr_[i]; spZero = i == 0 && sprite0Line_; break; }
        }
    if (spZero && bg && px != 255) sprite0Hit_ = true;
}
u8 entry = 0;
if (sp && (!bg || !(spAttr & 0x20))) entry = 0x10 | ((spAttr & 3) << 2) | sp;
else if (bg) entry = (bgPal << 2) | bg;
else if (!rendering_ && (v_ & 0x3F00) == 0x3F00) entry = paletteIndex(v_);
pixels[scanline * kScreenW + px] = pixelColor(palette_[entry]);
```
`tick()`: conserva las líneas de avance, punto impar, frameCount y vblank que ya tienes (están bien) y sigue con:
```cpp
const bool visible = scanline < 240;
if (rendering_ && (visible || scanline == 261)) {
    if ((dot >= 2 && dot <= 257) || (dot >= 322 && dot <= 337)) shiftTileRegisters();
    if (visible && dot >= 1 && dot <= 256) renderPixel();
    if ((dot >= 1 && dot <= 256) || (dot >= 321 && dot <= 336)) fetchTile();
    if (dot == 257) { loadTileRegisters(); v_ = (v_ & ~0x041F) | (t_ & 0x041F); }
    if (dot == 337) loadTileRegisters();
    if (dot == 337 || dot == 339) readMem(0x2000 | (v_ & 0x0FFF));
    if (scanline == 261 && dot >= 280 && dot <= 304) v_ = (v_ & ~0x7BE0) | (t_ & 0x7BE0);
    if (visible && dot >= 1 && dot <= 256) evaluateSprites();
    if (dot >= 257 && dot <= 320) fetchSprites();
} else if (visible && dot >= 1 && dot <= 256) renderPixel();
rendering_ = (mask_ & 0x18) != 0;
```
Agrega los `static_cast` que hagan falta para no tener avisos.
