codigo=0 cortado=false turnos=13 segundos=1123 error=false

Reporte:

- Archivos: `src/app/scaling.cpp` (nuevo, ~100 líneas) y `src/app/video.cpp` reescrito (~135 líneas). Ningún `.h` tocado.
- `scaling.cpp`: geometría con double y conversión a float al devolver; Scale2x/Scale3x tal cual el encargo, bordes repitiendo el píxel propio. Añadí `<cstddef>` para `std::size_t` (el encargo solo listaba `<algorithm>` y `<cmath>`).
- `video.cpp`: el encargo decía "usa `tex->w` y `tex->h`", pero `SDL_Texture` es opaco en SDL3; uso `SDL_GetTextureSize` para comprobar tamaño en `ensure`, `drawScanlines` y `drawMask`. Si esa consulta fallase, se recrea la textura (camino raro, sin coste).
- En scaleMode 1 el clamp del ancho (`--kx`) sigue el encargo literal; puede dejar hueco vertical si `par > 1`, que es lo indicado.
- Sin compilar aquí: no verificado con /W4. El coordinador debería comprobar `SDL_GetTextureSize` (firma float*, bool) y los casts de `dst.h/src.h`.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

