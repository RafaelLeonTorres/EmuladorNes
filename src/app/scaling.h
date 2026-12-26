// Geometría del escalado y escaladores Scale2x/Scale3x. No usa SDL.
#pragma once
#include "../core/common.h"

namespace nes::scaling {

struct Rect { float x, y, w, h; };

// Zona visible de la imagen de 256x240 según Config::overscan.
Rect source(int overscan);
// Dónde se dibuja 'src' centrado en una salida de outW x outH (Config::aspect y Config::scaleMode).
// En múltiplo entero los dos ejes usan factores enteros: la proporción queda aproximada.
Rect destination(int outW, int outH, const Rect& src, int aspect, int scaleMode);
// 'out' mide (w*2) x (h*2) y (w*3) x (h*3).
void scale2x(const u32* in, int w, int h, u32* out);
void scale3x(const u32* in, int w, int h, u32* out);

} // namespace nes::scaling
