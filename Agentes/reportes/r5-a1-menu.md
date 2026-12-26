codigo=0 cortado=false turnos=8 segundos=188 error=false

Reporte:

- **Archivo cambiado:** solo `src/app/menu.cpp` (no toqué `.h` ni otros archivos).
- **1.** Agregué `utf8(path)` al namespace anónimo (con comentario breve sobre la página de códigos) y la usé en `isNes`, `e.path` y `e.name`. Las rutas quedan como UTF-8 real, coherente con cómo `scan` construye `dir` desde el argumento UTF-8.
- **2.** Partí el aviso en dos líneas: `"Copia archivos .nes en la carpeta Roms"` (y=84) y `"o arrastra uno a esta ventana."` (y=98).
- **3.** `pad = ascii("Mando: " + std::string(input.padName(0)))`; verifiqué en `input.cpp:128` que `padName` devuelve `const char*` nunca nula, así que `std::string(...)` es seguro. El recorte a 58 caracteres de `ascii` ahora incluye el prefijo "Mando: ".

Dudas: ninguna. No compilé ni ejecuté (no puedo); releí el archivo tras los cambios.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

