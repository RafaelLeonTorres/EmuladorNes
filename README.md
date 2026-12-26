# Emulador NES

Doble clic en `NesEmu.exe`. Abre el último juego que usaste o, la primera vez, la lista de juegos de la carpeta `Roms`.

Para agregar juegos, copia tus archivos `.nes` en `Roms`, o arrastra uno a la ventana.

![Jugando a CRIMSON REQUIEM](docs/imagenes/juego.png)

| Biblioteca de juegos | Menú de pausa |
|---|---|
| ![Biblioteca con la portada de cada juego](docs/imagenes/biblioteca.png) | ![Menú de pausa sobre el juego](docs/imagenes/pausa.png) |
| **Ranuras de guardado** | **Ajustes de vídeo** |
| ![Diez ranuras con miniatura y fecha](docs/imagenes/ranuras.png) | ![Opciones de tamaño, proporción y filtro](docs/imagenes/video.png) |

Las imágenes son de CRIMSON REQUIEM, un demo original de NES. El repositorio no trae ROMs.

## Controles

Conecta el mando Xbox antes o después de abrir el programa: funciona sin configurar nada. Un segundo mando es el jugador 2.

| NES | Mando Xbox | Teclado |
|---|---|---|
| Cruceta | Cruceta o palanca izquierda | Flechas |
| A | A | X |
| B | X | Z |
| Turbo A / Turbo B | B / Y | S / A |
| Start | Menú (☰) | Enter |
| Select | Vista (⧉) | Shift derecho |

| Función | Mando Xbox | Teclado |
|---|---|---|
| Menú de pausa (guardar, cargar, ajustes, biblioteca) | LB + RB | Esc |
| Avance rápido (mantener) | RT | Tab |
| Guardar estado / cargar estado | LT + RB / LT + LB | F5 / F8 |
| Ranura anterior / siguiente | — | F6 / F7 |
| Pausa / reiniciar | — | P / F2 |
| Captura / pantalla completa | — | F12 / F11 o Alt + Enter |

Se cambian en Ajustes > Controles y Ajustes > Atajos: pulsa una casilla y luego la tecla o el botón. Ahí también están el teclado del jugador 2, qué mando es de cada quién, la zona muerta y la velocidad del turbo. Esc siempre abre el menú.

## Ajustes

`config.ini` se crea la primera vez. Ciérralo todo antes de editarlo: el programa lo vuelve a escribir al salir.

- `escala`: tamaño de la ventana (1 a 6).
- Imagen, también en Ajustes > Video: `ajuste` (ajustar, entero, estirar), `aspecto` (tv, 4:3, cuadrado), `recorte` (no, vertical, todo), `filtro` (exacto, nitido, lineal), `escalador` (no, scale2x, scale3x), `lineas_tv`, `mascara_crt`, `limite_sprites` y `mostrar_fps`.
- `paleta`: nombre de un archivo `.pal` (192 o 1536 bytes) que pongas en la carpeta `Paletas`. Vacío usa la integrada.
- `volumen` (0 a 100). `latencia_ms`: si el sonido se corta, súbelo a 60 u 80.

Tus partidas quedan en `Partidas`: `.sav` es la batería del cartucho y `.estado`, el estado guardado.

## Qué juegos funcionan

Mappers 0, 1, 2, 3, 4, 7, 11 y 66, que cubren la mayor parte del catálogo de NES (NTSC). Si un juego usa otro, el programa lo dice.

No incluye: PAL, Famicom Disk System, sonido extra de cartuchos japoneses, ni las variantes raras de MMC3 y MMC1.

## Si algo falla

| Síntoma | Qué hacer |
|---|---|
| Windows dice «Windows protegió su PC» | El programa no está firmado. «Más información» y «Ejecutar de todas formas» |
| Falta `SDL3.dll` | Debe estar junto a `NesEmu.exe` |
| El mando no responde | La ventana debe estar activa. La lista de juegos muestra abajo el mando detectado |

## Compilar

Con Visual Studio 2022 (C++) o cualquier compilador de C++20 y CMake:

```
cmake -B build
cmake --build build --config Release
```

Si no encuentra SDL3, CMake lo descarga. `src/core` es la consola y no depende de SDL; `src/app` es la aplicación; `tests` son las pruebas sin pantalla (`tests/suite.sh` corre las ROMs de https://github.com/christopherpow/nes-test-roms).

El plan está en `PLAN.md` y lo que pasó al construirlo, en `BITACORA.md`.
