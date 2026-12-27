codigo=0 cortado=false turnos=11 segundos=420 error=false

Reporte:

- Archivos creados: `src/app/cheats.cpp` (copiado tal cual del encargo) y `src/app/ui/cheats.cpp`.
- En `ui/cheats.cpp` moví los `static char code/name` antes de `IsWindowAppearing()`; el encargo los declaraba después y usarlos ahí no compilaría. Es la única desviación.
- Añadí `<algorithm>` (para `std::min`) y `<cstddef>` además de los incluidos pedidos.
- `cheats.cpp` usa `toPath`, `readFile` y `writeFileSafe` de `files.h`, y `decodeGameGenie` llega por `genie.h` desde `cheats.h`; coincide con las firmas declaradas.
- No compilé ni ejecuté; revisado a mano. Sin avisos previstos: conversiones explícitas en `static_cast<int>(i)`, `std::ptrdiff_t` para el erase, y tamaño de buffer con `sizeof`.
- Duda menor: si un código queda inválido tras editar, no se limpia solo; se mantiene hasta Añadir o Quitar.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

