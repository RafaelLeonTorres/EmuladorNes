<!-- pensar: 0 -->
# Encargo: `src/app/menu.cpp`

Lee SOLO `src/app/menu.h`. No busques ni abras nada más. Usa **SDL 3** (no SDL 2): las funciones devuelven `bool` (true = bien). Escribe el archivo con Write, de una sola vez.

`Actions` tiene los bool `up, down, pageUp, pageDown, accept`. `Input` tiene `padCount()` y `padName(i)`. Nada debe lanzar excepciones: usa las versiones de `std::filesystem` con `std::error_code`.

- `scan(folder)`: guarda la ruta seleccionada, limpia la lista y recorre `std::filesystem::path(std::u8string(...))` con `recursive_directory_iterator(dir, directory_options::skip_permission_denied, ec)`, avanzando con `it.increment(ec)` y saliendo si hay error. Agrega archivos con extensión `.nes` (sin importar mayúsculas): `path` = ruta UTF-8, `name` = nombre sin extensión en UTF-8 (convierte con `reinterpret_cast<const char*>(u8.c_str())`). Ordena por nombre en minúsculas. Recupera la selección con `select`. `index_` siempre queda dentro de la lista, o 0.
- `select(path)`: si está en la lista, `index_` = su posición.
- `update(actions)`: lista vacía → `""`. up/down con vuelta al final; pageUp/pageDown de 10 en 10 con tope; `accept` devuelve la ruta; si no, `""`.
- `draw(r, input, message)`: `SDL_RenderDebugText` solo dibuja ASCII (8×8 px): escribe los textos SIN acentos ni eñes y pasa los nombres por una función `ascii()` que cambia cada carácter no ASCII por `?` (un solo `?` por carácter UTF-8: omite los bytes 0x80-0xBF) y corta a 58 letras.
  1. `SDL_SetRenderLogicalPresentation(r, 512, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX)`; fondo (12, 14, 34) con `SDL_RenderClear`.
  2. Título "EMULADOR NES" en azul claro (110, 190, 255) con `SDL_SetRenderScale(r, 3, 3)` en (8, 7) y vuelve a escala 1.
  3. Lista de hasta 32 filas de 11 px desde y = 70, x = 32, con la selección centrada cuando hay más. La elegida lleva detrás un rectángulo (40, 90, 200) de x 24 a 488 y texto blanco; las demás (190, 195, 215).
  4. Lista vacía: "No hay juegos todavia." y "Copia archivos .nes en la carpeta Roms o arrastra uno a esta ventana."
  5. En y = 432: si hay mando, "Mando: " + nombre en verde (120, 220, 140); si no, "Conecta un mando Xbox o usa el teclado" en gris.
  6. En y = 450: "A / Enter: jugar    B / Esc: volver    LB+RB: abrir este menu". `message`, si no está vacío, en amarillo (255, 220, 90) en y = 414.
  7. Al final `SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED)`.
