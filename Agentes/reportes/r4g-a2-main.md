codigo=0 cortado=false turnos=17 segundos=782 error=false

Listo. `src/app/main.cpp` corregido con Edit, copiando el código del encargo tal cual.

**Cambios:**
- `App`: añadido `toastText`; `toast()` escribe ahí; borrado `fontDescUnused_`.
- Reemplazados `drawOverlay`/`drawGame` por la versión con `ascii()` + `SDL_RenderDebugText` (solo ASCII, el resto a `?`); el toast de `drawGame` usa `toastText`.
- `openRom` en error: mantiene el juego anterior (`audio.setPaused(true)`, `menuJustOpened = true`).
- `updateMenu`: ya no hace `return` tras `openRom(r)`; el menú se dibuja siempre.
- `main` fuera de los namespaces (cerrados antes), con `using namespace nes;` e `#include <cstdlib>`.
- Borradas las líneas `SDL_HINT_VIDEO_DRIVER "dummy"` y `(void)0;`.
- Ciclo principal completo (autotest + bucle con `SDL_DelayPrecise`, pausa/turbo, guardado y destrucción), copiado del encargo.

**Dudas/decisiones:**
- Para el fallo de ventana sin `SDL_Quit` usé `goto endblock;` saltando al bloque de destrucción (etiqueta dentro del bloque, después del `saveBattery`/`config.save`). Si prefieres otra forma (p. ej. bandera), lo cambio.
- Verificado que `kFrameHz`, `fastForward()`, `padCount()` y `buttons()` existen en los `.h`. No compilé ni ejecuté; releí el archivo completo.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

