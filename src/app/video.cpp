// Subida de la textura de la consola y dibujo centrado en la ventana.
#include "video.h"

namespace nes {

bool Video::init(SDL_Renderer* renderer) {
    renderer_ = renderer;
    texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_XRGB8888,
                                 SDL_TEXTUREACCESS_STREAMING, kScreenW, kScreenH);
    return texture_ != nullptr;
}

void Video::destroy() {
    if (texture_) {
        SDL_DestroyTexture(texture_);
        texture_ = nullptr;
    }
}

void Video::draw(const u32* pixels, const Config& config) {
    if (!texture_) return;

    SDL_UpdateTexture(texture_, nullptr, pixels, kScreenW * 4);
    SDL_SetTextureScaleMode(texture_, config.smooth ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);

    int outW = 0, outH = 0;
    if (!SDL_GetCurrentRenderOutputSize(renderer_, &outW, &outH)) return;

    // 256x240 con píxeles 8:7 (televisor) o cuadrados.
    const double aspect = (config.tvAspect ? 256.0 * 8.0 / 7.0 : 256.0) / 240.0;

    // La imagen más grande que quepa manteniendo el aspecto, centrada.
    double w = static_cast<double>(outW);
    double h = w / aspect;
    if (h > outH) {
        h = outH;
        w = h * aspect;
    }

    SDL_FRect dst;
    dst.x = static_cast<float>((outW - w) / 2.0);
    dst.y = static_cast<float>((outH - h) / 2.0);
    dst.w = static_cast<float>(w);
    dst.h = static_cast<float>(h);

    SDL_RenderTexture(renderer_, texture_, nullptr, &dst);
}

} // namespace nes
