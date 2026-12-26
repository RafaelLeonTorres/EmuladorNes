// Geometría del escalado y escaladores Scale2x/Scale3x.
#include "scaling.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace nes::scaling {

Rect source(int overscan) {
    if (overscan == 1) return {0.f, 8.f, 256.f, 224.f};
    if (overscan == 2) return {8.f, 8.f, 240.f, 224.f};
    return {0.f, 0.f, 256.f, 240.f};
}

Rect destination(int outW, int outH, const Rect& src, int aspect, int scaleMode) {
    if (scaleMode == 2) return {0.f, 0.f, static_cast<float>(outW), static_cast<float>(outH)};

    // Ancho real de cada píxel de la consola.
    double par = 1.0;
    if (aspect == 0) par = 8.0 / 7.0;
    else if (aspect == 1) par = 1.25;

    const double imageW = src.w * par;
    const double imageH = src.h;
    double w, h, x, y;

    if (scaleMode == 1) {
        // Vertical: el mayor factor entero que quepa con píxel cuadrado. Horizontal: el entero
        // más cercano a la proporción que quepa, nunca menor que el vertical.
        const int srcW = static_cast<int>(src.w);
        const int ky = std::max(1, std::min(static_cast<int>(outH / imageH), outW / srcW));
        const int kx = std::max(ky, std::min(static_cast<int>(std::lround(ky * par)), outW / srcW));
        w = src.w * kx;
        h = src.h * ky;
        x = std::floor((outW - w) / 2.0);
        y = std::floor((outH - h) / 2.0);
    } else {
        const double k = std::min(static_cast<double>(outW) / imageW,
                                  static_cast<double>(outH) / imageH);
        w = imageW * k;
        h = imageH * k;
        x = (outW - w) / 2.0;
        y = (outH - h) / 2.0;
    }
    return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h)};
}

void scale2x(const u32* in, int w, int h, u32* out) {
    for (int y = 0; y < h; ++y) {
        const u32* row = in + static_cast<std::size_t>(y) * w;
        for (int x = 0; x < w; ++x) {
            const u32 P = row[x];
            const u32 A = y > 0 ? row[x - w] : P;
            const u32 B = x + 1 < w ? row[x + 1] : P;
            const u32 C = x > 0 ? row[x - 1] : P;
            const u32 D = y + 1 < h ? row[x + w] : P;
            u32* o = out + (static_cast<std::size_t>(y) * 2) * (w * 2) + static_cast<std::size_t>(x) * 2;
            o[0] = (C == A && C != D && A != B) ? A : P;
            o[1] = (A == B && A != C && B != D) ? B : P;
            o[w * 2]     = (D == C && D != B && C != A) ? C : P;
            o[w * 2 + 1] = (B == D && B != A && D != C) ? D : P;
        }
    }
}

// Vecinos de E: arriba A B C, media D E F, abajo G H I. En los bordes se repite el propio píxel.
void scale3x(const u32* in, int w, int h, u32* out) {
    for (int y = 0; y < h; ++y) {
        const u32* row = in + static_cast<std::size_t>(y) * w;
        const u32* up = y > 0 ? row - w : row;
        const u32* dn = y + 1 < h ? row + w : row;
        for (int x = 0; x < w; ++x) {
            const int xl = x > 0 ? x - 1 : x;
            const int xr = x + 1 < w ? x + 1 : x;
            const u32 A = up[xl], B = up[x], C = up[xr];
            const u32 D = row[xl], E = row[x], F = row[xr];
            const u32 G = dn[xl], H = dn[x], I = dn[xr];

            // Las cuatro esquinas que se redondean; los lados combinan dos de ellas.
            const bool tl = D == B && B != F && D != H;
            const bool tr = B == F && B != D && F != H;
            const bool bl = D == H && D != B && H != F;
            const bool br = H == F && D != H && B != F;

            u32* o = out + (static_cast<std::size_t>(y) * 3) * (w * 3) + static_cast<std::size_t>(x) * 3;
            o[0]         = tl ? D : E;
            o[1]         = (tl && E != C) || (tr && E != A) ? B : E;
            o[2]         = tr ? F : E;
            o[w * 3]     = (tl && E != G) || (bl && E != A) ? D : E;
            o[w * 3 + 1] = E;
            o[w * 3 + 2] = (tr && E != I) || (br && E != C) ? F : E;
            o[w * 6]     = bl ? D : E;
            o[w * 6 + 1] = (bl && E != I) || (br && E != G) ? H : E;
            o[w * 6 + 2] = br ? F : E;
        }
    }
}

} // namespace nes::scaling
