<!-- pensar: 1000 -->
# Encargo: menú y programa principal

Lee `src/app/menu.h`, `src/app/input.h`, `src/app/audio.h`, `src/app/config.h` y `src/core/nes.h`. Escribe `src/app/menu.cpp` y `src/app/main.cpp`. Usa **SDL 3** (no SDL 2): `SDL_CreateWindowAndRenderer`, `SDL_RenderTexture`, `SDL_FRect`, `SDL_RenderDebugText`, `SDL_EVENT_QUIT`, `SDL_EVENT_DROP_FILE` (ruta en `e.drop.data`). Las funciones devuelven `bool` (true = bien). Incluye `<SDL3/SDL_main.h>` en main.cpp.

Las rutas son UTF-8: conviértelas con `std::filesystem::path(std::u8string(...))` y de vuelta con `.u8string()`. Usa las versiones con `std::error_code` de filesystem: nada debe lanzar excepciones. SDL_RenderDebugText solo dibuja ASCII: escribe los textos sin acentos ni ñ, y reemplaza por `?` lo que no sea ASCII en los nombres.

## menu.cpp

- `scan`: recorre la carpeta (`recursive_directory_iterator` con `skip_permission_denied`), extensión `.nes` sin importar mayúsculas, nombre sin extensión, orden alfabético sin importar mayúsculas. Conserva la selección si la ruta sigue existiendo.
- `update`: up/down de uno en uno con vuelta al final; pageUp/pageDown de 10 en 10 con tope; accept devuelve la ruta.
- `draw`: pone `SDL_SetRenderLogicalPresentation(r, 512, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX)`, fondo azul muy oscuro, título "EMULADOR NES" al doble (con SDL_SetRenderScale), lista de hasta 24 ROMs centrada en la selección, con la elegida sobre una barra. Abajo: el nombre del primer mando, o "Conecta un mando Xbox o usa el teclado"; y "A: jugar   B: volver   LB+RB: este menu". Si no hay ROMs: "Pon tus archivos .nes en la carpeta Roms o arrastra uno aqui". `message` en amarillo si no está vacío. Al final quita la presentación lógica (`SDL_LOGICAL_PRESENTATION_DISABLED`) y la escala 1.

## main.cpp

- Carpeta base: `SDL_GetBasePath()`. `config.ini` en la base (si no existe, se crea). ROMs en `Roms`. Partidas en `Partidas` (se crea al necesitarla): `<rom>.sav` para la batería y `<rom>.estado` para el estado.
- Inicio: `SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)`; el audio se inicializa aparte, para que un fallo no impida jugar. Ventana "Emulador NES" redimensionable, tamaño 256*escala*(8/7 si aspecto TV) × 240*escala. `SDL_SetRenderVSync(r, 0)`. Textura `SDL_PIXELFORMAT_XRGB8888`, STREAMING, 256×240, filtro NEAREST o LINEAR.
- ROM inicial: el primer argumento que no empiece con `--`; si no, `lastRom` si existe; si no, el menú. También acepta archivos arrastrados a la ventana.
- Al abrir una ROM: lee el archivo (máximo 64 MB), `nes.load`; si falla, muestra el mensaje de error y sigue en el menú. Si hay batería carga el `.sav` (solo si su tamaño coincide con `prgRam`). Actualiza `lastRom` y el título de la ventana. Antes de abrir otra, guarda la batería de la anterior.
- Batería: guárdala al cambiar de juego, al salir, al abrir el menú y cada 30 s si cambió. Escribe en un `.tmp` y renómbralo, para no perder la partida si se corta la luz.
- Ciclo principal, en este orden, para que la respuesta al control sea mínima:
  1. Espera con `SDL_DelayPrecise` hasta el instante del siguiente cuadro (reloj `SDL_GetTicksNS`, periodo 1e9 / 60.0988). Si va más de 3 cuadros atrasado, vuelve a empezar la cuenta desde ahora. En avance rápido no espera.
  2. `SDL_PollEvent` hasta vaciar (salir, mandos, archivos, pérdida de foco) y `input.update()`.
  3. Acciones. Si hay menú: `menu.update` y dibujar. Si no y no hay pausa: `nes.setButtons(0/1)`, `nes.audio.setRate(audio.targetRate())`, `nes.runFrame()`.
  4. `SDL_UpdateTexture` y dibuja: centrada, tan grande como quepa, con proporción (256*8/7):240 o 256:240. Borde negro.
  5. `SDL_RenderPresent`; después `nes.audio.drain(muestras)` y `audio.push(...)`.
- En avance rápido emula 4 cuadros por vuelta y solo envía el audio del último.
- Al abrir el menú o pausar: `audio.setPaused(true)`. Al cerrar el menú, espera a que se suelten los botones antes de pasarlos al juego (así el botón A del menú no dispara en el juego).
- Mensajes cortos de 2 segundos sobre el juego, con un rectángulo oscuro detrás: "Estado guardado", "Estado cargado", "No hay estado guardado", "Pausa" (fijo mientras dure), y "Mando conectado: ..." / "Mando desconectado".
- `--autotest N`: sin menú, corre N cuadros sin esperar, imprime en stdout `frames=N pads=K rom=<nombre>` y sale con 0. Sirve para probar sin pantalla.
- Al salir: guarda batería y config, y cierra SDL. Sin variables globales mutables: mete el estado en una `struct App`.
