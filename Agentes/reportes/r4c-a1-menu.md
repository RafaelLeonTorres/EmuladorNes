codigo=0 cortado=false turnos=22 segundos=610 error=false

Archivo escrito: `src/app/menu.cpp` (~170 líneas).

**Decisiones**
- `scan`: recuerda la ruta seleccionada antes de limpiar y la recupera con `select` tras ordenar; usa `path(std::u8string(reinterpret_cast<const char8_t*>(folder.c_str())))`, iterator con `skip_permission_denied` + `error_code`, avance con `it.increment(ec)` y salida si `ec`. Filtro de archivos con `is_regular_file(ec)` para no lanzar si un entry desaparece durante el recorrido; extensión `.nes` en minúsculas. Orden por `lower(name)`.
- `update`: up/down con vuelta circular; pageUp/pageDown ±10 con topes (se aplican tras up/down por si vienen juntas); `accept` devuelve la ruta; lista vacía → `""`. `index_` siempre dentro de [0, n).
- `draw`: lienzo lógico 512×480 letterbox, título ×3 en (8,7), ventana de 32 filas con selección centrada (`first = idx-15` recortado), fondo azul (40,90,200) de x=24 a x=488 tras la fila elegida, pie con mando/teclado y ayuda, mensaje amarillo en y=414, presentación desactivada al final.
- `ascii()`: un solo `?` por carácter UTF-8 (omite bytes 0x80–0xBF) y corte a 58 letras; todos los textos literales van sin acentos ni eñes.

**Dudas**
- El mensaje de lista vacía no cabía en una línea de 512 px (69 chars × 8 px), así que lo partí en dos líneas ("…a esta" / "ventana."). Si preferís truncar en vez de partir, es un cambio de una línea.
- No compilé ni ejecuté: verificado solo releyendo.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

