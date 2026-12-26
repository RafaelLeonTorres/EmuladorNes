<!-- pensar: 0 -->
# Encargo: `src/app/main.cpp` no compila

Lee solo `src/app/main.cpp`. Aplica estos tres cambios con Edit y termina. No busques nada.

1. `SDL_ERRORBOX_ERROR` no existe: es `SDL_MESSAGEBOX_ERROR` (dos veces).
2. Si falla la ventana, el `goto endblock` no compila. Reemplaza las dos líneas `exitCode = 1; ...` y `goto endblock;` por `return 1;`.
3. Borra la línea `endblock:`.
