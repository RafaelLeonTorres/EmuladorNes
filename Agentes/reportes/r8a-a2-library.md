codigo=0 cortado=false turnos=16 segundos=1704 error=false

Archivo creado: `src/app/ui/library.cpp` (314 líneas).

- Portadas con caché `g_covers` por nombre, `coverFor` y `releaseCovers` tal como pedía el encargo.
- Cuadrícula y lista comparten la lógica de foco/clic/X en un auxiliar (`itemCommon`); jugar y favoritos se difieren a después de `ImGui::End()` para no mutar la biblioteca durante el recorrido.
- Textos de fecha y tiempo con `SDL_TimeToDateTime` y `std::snprintf`; filtro sin distinguir mayúsculas.

Dudas/decisiones:
- Añadí `<cstdint>` antes que `"../app.h"` porque `GameEntry` usa `std::int64_t`/`u8` y, si `common.h` no los trajera ya, el TU fallaría; es inocuo si ya llegan.
- En el pie, si no hay entrada para `app.selected` muestro una línea vacía (el encargo no indicaba texto).
- No compilado ni probado aquí; lo verificará el coordinador.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

