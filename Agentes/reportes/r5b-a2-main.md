codigo=0 cortado=false turnos=5 segundos=95 error=false

Listo. Los tres cambios aplicados en `src/app/main.cpp`:

1. `SDL_ERRORBOX_ERROR` → `SDL_MESSAGEBOX_ERROR` (líneas 295 y 312).
2. En el fallo de ventana: `exitCode = 1; ... goto endblock;` sustituido por `return 1;`.
3. Se borró la etiqueta `endblock:`.

Nota: al salir con `return 1;` no se llama `SDL_Quit()`, pero es consistente con el comentario original y con lo que pedía el encargo. No compilé ni probé (no puedo); solo relectura hecha.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

