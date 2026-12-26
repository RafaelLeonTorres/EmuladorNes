codigo=0 cortado=false turnos=8 segundos=250 error=false

Reporte:

- `src/app/ui/pause.cpp`: "Juegos" → "Biblioteca" (sigue con `app.showGames()`); "Salir" → `app.requestExit()`. Añadido `drawExitConfirm` copiado tal cual del encargo.
- `src/app/ui/settings.cpp`: en General, Combo "Al abrir" y checkbox "Confirmar al salir". Pestaña nueva "Carpetas" tras Audio: ruta de Roms, lista de `c.romFolders` con PushID/Quitar (el borrado fuera del bucle vía índice guardado) y botón "Añadir carpeta...".
- Añadido `<cstddef>` para `std::size_t`. No se tocaron los `.h`; `drawExitConfirm`, `requestExit`, `removeFolder` y `addFolderDialog` ya están declarados.
- Sin compilar aquí (no puedo); el coordinador debe verificarlo con /W4.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

