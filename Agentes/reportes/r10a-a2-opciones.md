codigo=0 cortado=false turnos=16 segundos=1189 error=false

El ancho original era 560 y el alto 440; el encargo pide cambiar solo el alto a 560, lo cual quedó correcto.

## Reporte

- **`src/app/config.cpp`**: en `load`, sección `[video]` añadidas las claves `ajuste`, `aspecto`, `recorte`, `filtro`, `escalador` (comparando con `lower(value)`, valor desconocido ignorado), `lineas_tv`, `mascara_crt`, `limite_sprites`, `mostrar_fps` (parseBool) y `paleta`. Mantenidas las claves antiguas `aspecto_tv` (→ aspect 0/2) y `suavizado` (→ filter 2/0). En `save`, reemplazadas `aspecto_tv`/`suavizado` por las nuevas claves de texto con tablas `static const char*` locales.
- **`src/app/ui/settings.cpp`**: alto de ventana a `560.0f * scale`; pestaña Video sustituida por los combos (Tamaño, Proporción con comillas partidas para "4:3", Recortar bordes, Filtro, Escalador con índice `up = upscale - 1`), checkboxes de scanlines, máscara CRT, quitar límite de sprites (con `applyVideo()`), mostrar FPS, y combo de paleta alimentado por `paletteFiles(app.base + "Paletas")` en un `static std::vector<std::string>` rellenado con `IsWindowAppearing`. Añadidos includes `"../files.h"`, `<filesystem>`, `<string>`, `<system_error>`, `<vector>` y el helper en namespace anónimo.
- No compilé ni ejecuté; revisado manualmente. Nota: durante la edición del bloque de `save` metí un fragmento provisional erróneo que corregí en el paso siguiente — el archivo final está limpio.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

