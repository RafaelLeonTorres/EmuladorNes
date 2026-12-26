// Subida de la textura de la consola y dibujo centrado en la ventana.
#include "video.h"
#include "scaling.h"
#include <algorithm>
#include <cmath>

namespace nes {

bool Video::ensure(SDL_Texture*& tex, int w, int h, SDL_TextureAccess access) {
    if (tex) {
        float tw = 0.f, th = 0.f;
        if (SDL_GetTextureSize(tex, &tw, &th) && static_cast<int>(tw) == w && static_cast<int>(th) == h)
            return true;
        SDL_DestroyTexture(tex);
        tex = nullptr;
    }
    tex = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_XRGB8888, access, w, h);
    return tex != nullptr;
}

bool Video::init(SDL_Renderer* renderer) {
    renderer_ = renderer;
    return ensure(frame_, kScreenW, kScreenH, SDL_TEXTUREACCESS_STREAMING);
}

void Video::destroy() {
    SDL_DestroyTexture(frame_); frame_ = nullptr;
    SDL_DestroyTexture(sharp_); sharp_ = nullptr;
    SDL_DestroyTexture(lines_); lines_ = nullptr;
    SDL_DestroyTexture(mask_); mask_ = nullptr;
}

void Video::draw(const u32* pixels, const Config& config) {
    if (!renderer_) return;

    // Preescalado Scale2x/3x sobre la imagen de la consola.
    const int f = std::clamp(config.upscale, 1, 3);
    const u32* datos = pixels;
    if (f > 1) {
        scaled_.resize(static_cast<std::size_t>(kScreenW * f) * static_cast<std::size_t>(kScreenH * f));
        if (f == 2) scaling::scale2x(pixels, kScreenW, kScreenH, scaled_.data());
        else scaling::scale3x(pixels, kScreenW, kScreenH, scaled_.data());
        datos = scaled_.data();
    }

    if (!ensure(frame_, kScreenW * f, kScreenH * f, SDL_TEXTUREACCESS_STREAMING)) return;
    SDL_UpdateTexture(frame_, nullptr, datos, kScreenW * f * 4);

    int outW = 0, outH = 0;
    if (!SDL_GetCurrentRenderOutputSize(renderer_, &outW, &outH)) return;

    const scaling::Rect crop = scaling::source(config.overscan);
    const scaling::Rect d = scaling::destination(outW, outH, crop, config.aspect, config.scaleMode);

    // El recorte se aplica sobre la imagen ya preescalada.
    SDL_FRect src{crop.x * f, crop.y * f, crop.w * f, crop.h * f};
    SDL_FRect dst{d.x, d.y, d.w, d.h};

    if (config.filter == 1) {
        drawSharp(src, dst);
    } else {
        SDL_SetTextureScaleMode(frame_, config.filter == 2 ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
        SDL_RenderTexture(renderer_, frame_, &src, &dst);
    }

    if (config.scanlines) drawScanlines(dst, static_cast<int>(crop.h));
    if (config.crtMask) drawMask(dst);
}

void Video::drawSharp(const SDL_FRect& src, const SDL_FRect& dst) {
    // Primero ampliación entera a un destino intermedio y luego lineal hasta la ventana.
    const int n = std::max(1, static_cast<int>(dst.h / src.h));
    const int w = static_cast<int>(src.w) * n;
    const int h = static_cast<int>(src.h) * n;
    if (!ensure(sharp_, w, h, SDL_TEXTUREACCESS_TARGET)) return;

    SDL_SetRenderTarget(renderer_, sharp_);
    SDL_SetTextureScaleMode(frame_, SDL_SCALEMODE_NEAREST);
    SDL_RenderTexture(renderer_, frame_, &src, nullptr);
    SDL_SetRenderTarget(renderer_, nullptr);

    SDL_SetTextureScaleMode(sharp_, SDL_SCALEMODE_LINEAR);
    SDL_RenderTexture(renderer_, sharp_, nullptr, &dst);
}

void Video::drawScanlines(const SDL_FRect& dst, int rows) {
    const int h = std::clamp(static_cast<int>(std::lround(dst.h)), 1, 4096);
    float lw = 0.f, lh = 0.f;
    if (!lines_ || !SDL_GetTextureSize(lines_, &lw, &lh) || static_cast<int>(lh) != h || linesRows_ != rows) {
        if (!ensure(lines_, 1, h, SDL_TEXTUREACCESS_STATIC)) return;
        std::vector<u32> v(static_cast<std::size_t>(h));
        for (int y = 0; y < h; ++y) {
            // Una línea oscura cada 'rows' filas de la consola, repetida a lo alto de dst.
            const double pos = (y + 0.5) * rows / h;
            const double frac = pos - std::floor(pos);
            v[static_cast<std::size_t>(y)] = frac > 0.6 ? 0xFF8C8C8Cu : 0xFFFFFFFFu;
        }
        SDL_UpdateTexture(lines_, nullptr, v.data(), 4);
        linesRows_ = rows;
        SDL_SetTextureBlendMode(lines_, SDL_BLENDMODE_MOD);
        SDL_SetTextureScaleMode(lines_, SDL_SCALEMODE_NEAREST);
    }
    SDL_RenderTexture(renderer_, lines_, nullptr, &dst);
}

void Video::drawMask(const SDL_FRect& dst) {
    const int w = std::clamp(static_cast<int>(std::lround(dst.w)), 1, 8192);
    float mw = 0.f, mh = 0.f;
    if (!mask_ || !SDL_GetTextureSize(mask_, &mw, &mh) || static_cast<int>(mw) != w) {
        if (!ensure(mask_, w, 1, SDL_TEXTUREACCESS_STATIC)) return;
        std::vector<u32> v(static_cast<std::size_t>(w));
        for (int x = 0; x < w; ++x)
            v[static_cast<std::size_t>(x)] = x % 3 == 0 ? 0xFFFFC0C0u
                              : x % 3 == 1 ? 0xFFC0FFC0u : 0xFFC0C0FFu;
        SDL_UpdateTexture(mask_, nullptr, v.data(), w * 4);
        SDL_SetTextureBlendMode(mask_, SDL_BLENDMODE_MOD);
        SDL_SetTextureScaleMode(mask_, SDL_SCALEMODE_NEAREST);
    }
    SDL_RenderTexture(renderer_, mask_, nullptr, &dst);
}

} // namespace nes
