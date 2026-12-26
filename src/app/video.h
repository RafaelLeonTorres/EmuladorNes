// Dibuja la imagen de la consola en la ventana.
#pragma once
#include <SDL3/SDL.h>
#include <vector>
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
    // Sube 'pixels' (256x240, 0xFFRRGGBB) y los dibuja según las opciones de video de config.
    void draw(const u32* pixels, const Config& config);

private:
    // Crea tex o la recrea si cambia el tamaño. false si SDL no puede.
    bool ensure(SDL_Texture*& tex, int w, int h, SDL_TextureAccess access);
    void drawSharp(const SDL_FRect& src, const SDL_FRect& dst);  // ampliación entera y después lineal
    void drawScanlines(const SDL_FRect& dst, int rows);          // rows = filas de la consola visibles
    void drawMask(const SDL_FRect& dst);

    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* frame_ = nullptr;    // el cuadro, ya pasado por Scale2x/3x
    SDL_Texture* sharp_ = nullptr;    // destino intermedio del filtro nítido suave
    SDL_Texture* lines_ = nullptr;    // 1 x alto: se multiplica sobre la imagen
    SDL_Texture* mask_ = nullptr;     // ancho x 1: ídem
    int linesRows_ = 0;               // filas con las que se generó lines_
    std::vector<u32> scaled_;         // salida de Scale2x/3x
};

} // namespace nes
