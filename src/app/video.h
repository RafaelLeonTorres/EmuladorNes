// Dibuja la imagen de la consola en la ventana.
#pragma once
#include <SDL3/SDL.h>
#include "../core/common.h"
#include "config.h"

namespace nes {

class Video {
public:
    Video() = default;
    ~Video() { destroy(); }
    Video(const Video&) = delete;
    Video& operator=(const Video&) = delete;

    bool init(SDL_Renderer* renderer);  // crea la textura de 256x240
    void destroy();                     // llamar antes de SDL_DestroyRenderer
    // Sube 'pixels' (256x240, 0xFFRRGGBB) y los dibuja centrados con la proporción y el filtro de config.
    void draw(const u32* pixels, const Config& config);

private:
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;
};

} // namespace nes
