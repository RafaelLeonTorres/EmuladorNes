codigo=0 cortado=false turnos=8 segundos=526 error=false

Reporte:

- Archivo: `src/app/main.cpp` reescrito (≈165 líneas), solo arranque, eventos, dibujo y ciclo; la lógica queda en `App`.
- Copié tal cual `pollEvents` y `drawFrame` del encargo; el resto sigue sus puntos 1–8.
- Argumentos nuevos: `--shot ruta.png` y `--screen games|pause|settings`; autotest oculta la ventana (`SDL_WINDOW_HIDDEN`) y tras los cuadros N guarda el PNG tras 5 pasadas de UI (lectura de píxeles antes del último present).
- Ventana con flags RESIZABLE + FULLSCREEN/HIDDEN según config y autotest; `video.init`, `ui::init` (mensaje y return 1 si falla), `audio.open` tolerante al fallo, `games.scan`.
- ROM inicial: argumento → `config.lastRom` si existe → pantalla Games. Salida: `saveBattery`, save de config fuera de autotest, `ui::shutdown`, `video.destroy`, destroy de renderer/window y `SDL_Quit` fuera del bloque.
- Duda menor: el encargo no dice qué hacer si `video.init` falla; sigo adelante (el aviso queda para draw). No compilé ni probé.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

