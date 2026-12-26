# Encargo: PPU 2C02

Lee `src/core/common.h`, `src/core/mapper.h` y `src/core/ppu.h`. Escribe tres archivos:

1. `src/core/ppu_private.inc`: estado y ayudantes privados.
2. `src/core/ppu.cpp`: encendido, registros, memoria, paleta y `serialize`.
3. `src/core/ppu_render.cpp`: `Ppu::tick()`, fondo, sprites y píxeles.

## Memoria

- `busRead(addr)` y `busWrite(addr, v)`: addr & 0x3FFF. Menos de $2000 va a `mapper_->ppuRead/ppuWrite`. $2000-$3EFF va a `vram_` según `mapper_->mirroring()` (tabla = (addr >> 10) & 3): Vertical usa tabla & 1; Horizontal usa tabla >> 1; SingleLow 0; SingleHigh 1; FourScreen la tabla completa.
- Paleta $3F00-$3FFF: índice addr & 0x1F; $10, $14, $18 y $1C son los mismos bytes que $00, $04, $08 y $0C. Se guardan 6 bits.
- Cada vez que la PPU pone una dirección en su bus llama a `mapper_->ppuAddress(addr & 0x3FFF, dots)` ANTES de leer o escribir: en TODAS las lecturas de imagen (tabla, atributo, patrón bajo y alto, también las falsas de sprites), tras la segunda escritura de $2006 y tras el incremento de `v` en $2007 si no se está dibujando.

## Registros (v y t de 15 bits, x de 3, w)

- Bus interno con caída: cada bit leído o escrito se conserva unos 600 ms (3 220 000 puntos). Guarda el valor y, por bit, el punto en que se refrescó; al leer, un bit vencido vale 0. Toda escritura a un registro refresca los 8 bits.
- $2000: `t` bits 10-11 = bits 0-1. Si activa el bit 7 durante vblank, `nmiLine()` ya da el flanco solo.
- $2001: guarda `mask_`. El efecto sobre "dibujo activo" llega un punto después (ver tick).
- $2002 lectura: bits 7 vblank, 6 sprite 0, 5 desborde; los 5 bajos salen del bus interno. Refresca solo los bits 5-7. Limpia vblank y `w`. Si se lee con `scanline == 241 && dot == 0`, vblank no se activará en ese cuadro (`suppressVbl_ = true`).
- $2003: `oamAddr_`. $2004 escritura: fuera del dibujo, `oam[oamAddr_++] = v` (el byte 2 de cada sprite se guarda con & 0xE3); durante el dibujo no escribe y hace `oamAddr_ += 4`. $2004 lectura: `oam[oamAddr_]`; durante el dibujo (líneas 0-239), `oamBuffer_`. Refresca los 8 bits.
- $2005: primera: `t` coarse X = v >> 3, `x` = v & 7. Segunda: `t` fine Y y coarse Y.
- $2006: primera: `t = (t & 0x00FF) | ((v & 0x3F) << 8)`. Segunda: byte bajo y `v = t`.
- $2007 lectura: si v & 0x3FFF < $3F00 devuelve el búfer y lo recarga; si es paleta devuelve la paleta de inmediato (bits 6-7 del bus interno; si `mask_ & 1`, el valor & 0x30) y recarga el búfer con la nametable que hay debajo (addr - 0x1000). Después incrementa v en 1 o 32 (`ctrl_ & 4`); si se está dibujando (líneas 0-239 y 261), en su lugar hace incremento de coarse X y de Y a la vez.
- $2007 escritura: escribe e incrementa igual.
- Los registros de solo escritura, al leerse, devuelven el bus interno.

## tick(): primero avanza, después procesa la posición nueva

```
dots++;
if (dot == 340) { dot = 0; if (scanline == 261) { scanline = 0; oddFrame_ = !oddFrame_; } else scanline++; }
else dot++;
if (scanline == 261 && dot == 339 && oddFrame_ && rendering_) dot = 340;   // punto que falta en cuadros impares
if (scanline == 240 && dot == 0) frameCount++;
if (scanline == 241 && dot == 1) { if (!suppressVbl_) nmiOccurred_ = true; suppressVbl_ = false; }
if (scanline == 261 && dot == 1) { nmiOccurred_ = sprite0Hit_ = spriteOverflow_ = false; }
if (scanline < 240 || scanline == 261) línea de dibujo (abajo)
rendering_ = (mask_ & 0x18) != 0;   // al final: por eso el efecto llega un punto después
```

### Fondo (si `rendering_`, líneas 0-239 y 261)

- Puntos 2-257 y 322-337: desplaza un bit los cuatro registros de 16 bits (patrón bajo/alto, atributo bajo/alto).
- Puntos 1-256 y 321-336, según (dot - 1) % 8: 0 → carga los registros con el azulejo ya leído (en los 8 bits bajos) y lee nametable `0x2000 | (v & 0x0FFF)`; 2 → lee atributo `0x23C0 | (v & 0x0C00) | ((v >> 4) & 0x38) | ((v >> 2) & 7)` y extrae sus 2 bits; 4 → patrón bajo `((ctrl_ & 0x10) << 8) + azulejo * 16 + fineY`; 6 → patrón alto (+8); 7 → incrementa coarse X (cambia de nametable en 31).
- Punto 256: además incrementa Y (fine Y, coarse Y; en 29 vuelve a 0 y cambia de nametable; en 31 vuelve a 0 sin cambiar).
- Punto 257: carga los registros y copia de `t` a `v` los bits 0x041F. Punto 337: carga los registros. Puntos 337 y 339: lecturas falsas de nametable.
- Línea 261, puntos 280-304: copia de `t` a `v` los bits 0x7BE0.

### Sprites

- Evaluación en líneas 0-239 (si `rendering_`), para la línea siguiente. Puntos 1-64: `oamBuffer_ = 0xFF`, y en los pares `oam2_[(dot - 1) >> 1] = 0xFF`. Puntos 65-256, exactamente así:
  ```
  if (dot == 65) { sprite0Next_=false; inRange_=false; oam2Pos_=0; bugCounter_=0; evalDone_=false; n_=(oamAddr_>>2)&63; m_=oamAddr_&3; }
  if (dot & 1) { oamBuffer_ = oam[(n_ << 2) | m_]; }
  else if (evalDone_) { n_ = (n_+1) & 63; if (oam2Pos_ >= 32) oamBuffer_ = oam2_[oam2Pos_ & 31]; }
  else {
    const int h = (ctrl_ & 0x20) ? 16 : 8;
    if (!inRange_ && scanline >= oamBuffer_ && scanline < oamBuffer_ + h) inRange_ = true;
    if (oam2Pos_ < 32) {
      oam2_[oam2Pos_] = oamBuffer_;
      if (inRange_) {
        if (dot == 66) sprite0Next_ = true;
        m_++; oam2Pos_++;
        if ((oam2Pos_ & 3) == 0) { inRange_ = false; m_ = 0; n_ = (n_+1) & 63; if (n_ == 0) evalDone_ = true; }
      } else { n_ = (n_+1) & 63; if (n_ == 0) evalDone_ = true; }
    } else {
      oamBuffer_ = oam2_[oam2Pos_ & 31];
      if (inRange_) {
        spriteOverflow_ = true; m_++;
        if (m_ == 4) { n_ = (n_+1) & 63; m_ = 0; }
        if (bugCounter_ == 0) bugCounter_ = 3;
        else if (--bugCounter_ == 0) { evalDone_ = true; m_ = 0; }
      } else { n_ = (n_+1) & 63; m_ = (m_+1) & 3; if (n_ == 0) evalDone_ = true; }  // error real del chip
    }
  }
  ```
  En el punto 256: `spriteCountNext_ = min(oam2Pos_, 32) / 4` (redondeado hacia abajo).
- Puntos 257-320 (líneas 0-239 y 261, si `rendering_`): `oamAddr_ = 0`. Ocho sprites, 8 puntos cada uno, i = (dot - 257) / 8, según (dot - 257) % 8: 0 y 2 → lecturas falsas de nametable; 4 → patrón bajo; 6 → patrón alto. Fila = scanline - oam2_[i*4], limitada a 0..h-1; volteo vertical con el bit 7 del atributo. 8×8: base `(ctrl_ & 8) << 9`. 8×16: base `(azulejo & 1) << 12`, azulejo & 0xFE, y +1 si la fila es ≥ 8. SIEMPRE se hacen las 8 lecturas, también las de sprites vacíos (el MMC3 cuenta con ellas), pero solo se activan los primeros `spriteCountNext_`. En la línea 261 no se activa ninguno.
- En el punto 257 pasa `sprite0Next_` a `sprite0Line_` (en la línea 261 queda false). La cantidad activa se actualiza al terminar las lecturas (punto 320).
- Si el bit 6 del atributo está puesto, voltea en horizontal al cargar.

### Píxel (líneas 0-239, puntos 1-256, px = dot - 1)

- Se calcula después de desplazar y ANTES de cargar los registros de ese punto. El bit de fondo es `0x8000 >> x`.
- Fondo solo si `mask_ & 8` y (px >= 8 o `mask_ & 2`). Sprites solo si `mask_ & 0x10` y (px >= 8 o `mask_ & 4`).
- Gana el primer sprite activo (índice menor) con píxel opaco en `px - X` de 0 a 7. Si su bit 5 está puesto y el fondo es opaco, se ve el fondo; aun así, ese sprite tapa a los siguientes.
- Sprite 0: si `sprite0Line_`, el sprite con índice 0 y el fondo son opacos en px y px != 255, `sprite0Hit_ = true` (no depende de la prioridad).
- Color de sprite: `0x10 + paleta * 4 + píxel`. Transparente: índice 0. Si no se está dibujando y v apunta a $3F00-$3FFF, usa ese color.
- `mask_ & 1`: color & 0x30. Énfasis (bits 5 rojo, 6 verde, 7 azul): si hay alguno, multiplica por 0.84 los canales NO elegidos cuando el color & 0x0F es menor que 0x0E.
- Para que sea rápido, precalcula una tabla de 512 colores (8 énfasis × 64) con `static const`.

Paleta RGB (64):
```
0x626262,0x001FB2,0x2404C8,0x5200B2,0x730076,0x800024,0x730B00,0x522800,0x244400,0x005700,0x005C00,0x005324,0x003C76,0x000000,0x000000,0x000000,
0xABABAB,0x0D57FF,0x4B30FF,0x8A13FF,0xBC08D6,0xD21269,0xC72E00,0x9D5400,0x607B00,0x209800,0x00A300,0x009942,0x007DB4,0x000000,0x000000,0x000000,
0xFFFFFF,0x53AEFF,0x9085FF,0xD365FF,0xFF57FF,0xFF5DCF,0xFF7757,0xFA9E00,0xBDC700,0x7AE700,0x43F611,0x26EF7E,0x2CD5F6,0x4E4E4E,0x000000,0x000000,
0xFFFFFF,0xB6E1FF,0xCED1FF,0xE9C3FF,0xFFBCFF,0xFFBDF4,0xFFC6C3,0xFFD59A,0xE9E681,0xCEF481,0xB6FB9A,0xA9FAC3,0xA9F0F4,0xB8B8B8,0x000000,0x000000
```

`serialize`: todo el estado, también los registros de desplazamiento, la evaluación, `oddFrame_`, `frameCount`, `dots` y `pixels`.
`Mapper` puede ser nullptr solo antes de `connect`; no hace falta comprobarlo en cada punto.

Se probará con ppu_vbl_nmi, sprite_hit_tests, sprite_overflow_tests, ppu_open_bus, ppu_read_buffer, oam_read, mmc3_test_2 y Mega Man 4.
