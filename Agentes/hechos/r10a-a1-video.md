<!-- pensar: 0 -->
# Encargo: escalado y filtros en `src/app/scaling.cpp` (nuevo) y `src/app/video.cpp`

Lee SOLO `src/app/scaling.h`, `src/app/video.h`, `src/app/video.cpp` y `src/app/config.h`. No abras nada más. Los `.h` ya están actualizados: NO los cambies. Escribe primero scaling.cpp y después video.cpp, cada uno completo con un Write. Sin avisos con /W4 (convierte con static_cast). Comentarios en español. Menos de 200 líneas cada uno.

## src/app/scaling.cpp
`#include "scaling.h"`, `<algorithm>`, `<cmath>`. Todo en `namespace nes::scaling`. NO uses SDL.

- `source(overscan)`: 1 → `{0, 8, 256, 224}`; 2 → `{8, 8, 240, 224}`; otro → `{0, 0, 256, 240}`.
- `destination(outW, outH, src, aspect, scaleMode)`:
  - scaleMode 2 (estirar): `{0, 0, outW, outH}`.
  - ancho de cada píxel `par`: aspect 0 → 8.0/7.0; 1 → 1.25; otro → 1.0. `imageW = src.w * par`, `imageH = src.h`.
  - scaleMode 1 (entero): `ky = max(1, parte entera de min(outH / imageH, outW / imageW))`; `kx = max(1, lround(ky * par))`; si `kx > 1 && kx * src.w > outW` → `--kx`. `w = src.w * kx`, `h = src.h * ky`. La posición es `floor((outW - w) / 2)`, `floor((outH - h) / 2)`.
  - otro (ajustar): `k = min(outW / imageW, outH / imageH)`; `w = imageW * k`, `h = imageH * k`; centrado.
- `scale2x(in, w, h, out)` (EPX). Para cada píxel P en (x, y), con A = arriba, B = derecha, C = izquierda, D = abajo (en los bordes repite el propio píxel):
  - `out[2y][2x]     = (C==A && C!=D && A!=B) ? A : P`
  - `out[2y][2x+1]   = (A==B && A!=C && B!=D) ? B : P`
  - `out[2y+1][2x]   = (D==C && D!=B && C!=A) ? C : P`
  - `out[2y+1][2x+1] = (B==D && B!=A && D!=C) ? D : P`
- `scale3x(in, w, h, out)`. Vecinos de E (bordes repetidos): fila de arriba A B C, fila media D E F, fila de abajo G H I. Los 9 píxeles de salida, por filas:
  - `E0 = (D==B && B!=F && D!=H) ? D : E`
  - `E1 = ((D==B && B!=F && D!=H && E!=C) || (B==F && B!=D && F!=H && E!=A)) ? B : E`
  - `E2 = (B==F && B!=D && F!=H) ? F : E`
  - `E3 = ((D==B && B!=F && D!=H && E!=G) || (D==H && D!=B && H!=F && E!=A)) ? D : E`
  - `E4 = E`
  - `E5 = ((B==F && B!=D && F!=H && E!=I) || (H==F && D!=H && B!=F && E!=C)) ? F : E`
  - `E6 = (D==H && D!=B && H!=F) ? D : E`
  - `E7 = ((D==H && D!=B && H!=F && E!=I) || (H==F && D!=H && B!=F && E!=G)) ? H : E`
  - `E8 = (H==F && D!=H && B!=F) ? F : E`

## src/app/video.cpp
`#include "video.h"`, `"scaling.h"`, `<algorithm>`, `<cmath>`.

- `ensure(tex, w, h, access)`: si `tex` ya tiene ese tamaño (usa `tex->w` y `tex->h`), true. Si no, destruye la anterior y crea `SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_XRGB8888, access, w, h)`; devuelve `tex != nullptr`.
- `init(renderer)`: guarda renderer_ y `return ensure(frame_, kScreenW, kScreenH, SDL_TEXTUREACCESS_STREAMING);`
- `destroy()`: destruye y pone a nullptr frame_, sharp_, lines_ y mask_.
- `draw(pixels, config)`:
  - si `!renderer_`, vuelve.
  - `const int f = std::clamp(config.upscale, 1, 3);` Si f > 1: `scaled_.resize(static_cast<std::size_t>(kScreenW * f) * static_cast<std::size_t>(kScreenH * f));` y llama scale2x o scale3x; sube scaled_.data() en vez de pixels.
  - `if (!ensure(frame_, kScreenW * f, kScreenH * f, SDL_TEXTUREACCESS_STREAMING)) return;` y `SDL_UpdateTexture(frame_, nullptr, datos, kScreenW * f * 4);`
  - tamaño de salida con `SDL_GetCurrentRenderOutputSize`; `const scaling::Rect crop = scaling::source(config.overscan);` y `const scaling::Rect d = scaling::destination(outW, outH, crop, config.aspect, config.scaleMode);`
  - `src` = crop multiplicado por f; `dst` = d.
  - filtro 1: `drawSharp(src, dst);`. Si no: `SDL_SetTextureScaleMode(frame_, config.filter == 2 ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);` y `SDL_RenderTexture(renderer_, frame_, &src, &dst);`
  - `if (config.scanlines) drawScanlines(dst, static_cast<int>(crop.h));` e `if (config.crtMask) drawMask(dst);`
- `drawSharp(src, dst)`: `const int n = std::max(1, static_cast<int>(dst.h / src.h));` tamaño `static_cast<int>(src.w) * n` x `static_cast<int>(src.h) * n`. `if (!ensure(sharp_, ..., SDL_TEXTUREACCESS_TARGET)) return;` Luego: `SDL_SetRenderTarget(renderer_, sharp_);` `SDL_SetTextureScaleMode(frame_, SDL_SCALEMODE_NEAREST);` `SDL_RenderTexture(renderer_, frame_, &src, nullptr);` `SDL_SetRenderTarget(renderer_, nullptr);` `SDL_SetTextureScaleMode(sharp_, SDL_SCALEMODE_LINEAR);` `SDL_RenderTexture(renderer_, sharp_, nullptr, &dst);`
- `drawScanlines(dst, rows)`: `const int h = std::clamp(static_cast<int>(std::lround(dst.h)), 1, 4096);` Si `!lines_ || lines_->h != h || linesRows_ != rows`: `ensure(lines_, 1, h, SDL_TEXTUREACCESS_STATIC)`; rellena un `std::vector<u32>` de h elementos: para cada y, `const double pos = (y + 0.5) * rows / h; const double frac = pos - std::floor(pos);` y el valor es `frac > 0.6 ? 0xFF8C8C8Cu : 0xFFFFFFFFu`; súbelo con `SDL_UpdateTexture(lines_, nullptr, v.data(), 4);`; guarda linesRows_ = rows; `SDL_SetTextureBlendMode(lines_, SDL_BLENDMODE_MOD);` `SDL_SetTextureScaleMode(lines_, SDL_SCALEMODE_NEAREST);`. Al final `SDL_RenderTexture(renderer_, lines_, nullptr, &dst);`
- `drawMask(dst)`: igual pero horizontal: `w` = ancho redondeado (clamp 1..8192); si `!mask_ || mask_->w != w`: textura w x 1; columna x: `x % 3 == 0 ? 0xFFFFC0C0u : x % 3 == 1 ? 0xFFC0FFC0u : 0xFFC0C0FFu`; `SDL_UpdateTexture(mask_, nullptr, v.data(), w * 4);`, mismo blend y modo. Dibuja sobre dst.
