# Bitácora

## Primera versión (24 de diciembre, rondas 1 a 5)

Dos agentes locales escribieron el emulador en 29 encargos (unas 2,5 h de agente); Claude escribió los contratos `.h`, compiló y corrigió con ellos. Los encargos están en `Agentes/hechos` y sus reportes en `Agentes/reportes`.

## Plan de mejoras (26 de diciembre)

### Fase 0: base segura

- Repositorio git en esta carpeta, rama `main`. Sin ROMs (`Roms` va vacía), partidas, binarios ni descargas.
- Dependencias en `third_party`: SDL3 3.4.22 (paquete oficial para Visual C++, SHA-256 comprobado) y Dear ImGui 1.93.1.
- ROMs de prueba en `tests/nes-test-roms` (commit `95d8f621` de christopherpow/nes-test-roms).
- `compilar.ps1` compila con Visual Studio; con `-Pruebas` corre las ROMs.
- Sin avisos de compilación (`ppu.cpp`, `resampler.cpp`, `menu.cpp`).
- El `.exe` enlaza el runtime de forma estática y usa optimización entre archivos.
- La versión anterior del programa quedó en `respaldo/v1` (fuera de git).

Resultados de partida, que ninguna fase debe empeorar:

| Prueba | Resultado |
|---|---|
| `nestest` | 8991 instrucciones correctas |
| `tests/suite.sh` | 82 pasan, 1 falla (`mmc3_test_2/6-MMC3_alt`, variante del chip; solo puede pasar una de 5 y 6) |
| Velocidad sin pantalla (Ryzen 7 5800X3D) | 5,5 veces el tiempo real |

### Fase 1: interfaz base

- Dear ImGui: menú de pausa (Continuar, Guardar, Cargar, Reiniciar, Ajustes, Juegos, Salir) y ajustes (General, Video, Audio). `main.cpp` quedó con el ciclo; la lógica está en `app.cpp`.
- Opción nueva: pausar si la ventana pierde el foco. El `config.ini` anterior sigue valiendo.
- Probar menús sin mando: `NesEmu.exe --autotest 30 --pad "leftshoulder+rightshoulder a" juego.nes` (nombres de botón de SDL), con `--shot captura.png` o `--screen games|pause|settings`.
- Con esa prueba salió un fallo, ya corregido: con mando, A no activaba el botón enfocado hasta mover la cruceta.
- Pruebas del núcleo sin cambios (82 pasan, 1 falla).
- Agentes: 4 encargos (`r6a`, `r6b`).

### Fase 2: biblioteca

- Cuadrícula y lista, búsqueda, orden, favoritos, carpetas añadidas con el diálogo de Windows y pestaña Carpetas en Ajustes. Con mando: A jugar, X opciones, Y favorito, LB/RB cambia la vista.
- Portadas en `Portadas\<juego>.png` (solo PNG). Si no hay, a los 30 s de juego se guarda una captura.
- `biblioteca.tsv` guarda favoritos, última vez y tiempo jugado; `config.ini` suma `al_abrir`, `confirmar_salida` y `[biblioteca]`.
- Corregido en la revisión: la carga de `biblioteca.tsv` descartaba todo; una ROM con *trainer* recortada leía fuera del archivo (ya pasaba antes); un BOM rompía la primera sección de `config.ini`.
- `menu.h` y `menu.cpp` (la lista anterior) ya no se usan.
- Agentes: 4 encargos (`r7a`, `r8a`, `r8b`).

### Fase 3: ranuras de guardado

- 10 ranuras por juego con miniatura y fecha. La 1 es el `.estado` de siempre; las demás, `.estado2`…`.estado10`. F5/F8 guardan y cargan la actual, F6/F7 la cambian.
- «Deshacer última carga» en la pantalla de cargar. F12 o «Captura» en la pausa guarda en `Capturas\`.
- Al cerrar un juego se escribe `Partidas\<juego>.auto` (solo tras 10 s de juego o si se había continuado) y al abrirlo se pregunta si continuar. No se ofrece si el `.sav` es más nuevo.
- Corregido: elegir en la biblioteca el juego ya abierto lo reiniciaba.
- El guion `--pad` admite `key:F6` para probar atajos de teclado.
- Agentes: 2 encargos (`r9a`). La pantalla de ranuras salió descuadrada y la rehice en la revisión.

### Fase 4: escalado y vídeo

- Ajustes > Video: ajustar, múltiplo entero o estirar; proporción 8:7, 4:3 o píxel cuadrado; recorte de bordes; píxel exacto, nítido suave o lineal; Scale2x y Scale3x; líneas de televisor y máscara CRT.
- Paletas `.pal` (192 o 1536 bytes) en `Paletas\`, opción de quitar el límite de 8 sprites y contador de FPS. `aspecto_tv` y `suavizado` del `config.ini` anterior se siguen leyendo.
- Corregido en la revisión: Scale2x leía el vecino equivocado, a Scale3x le sobraba una condición en las esquinas y el modo entero salía a 2× en la ventana por defecto.
- `app.cpp` pasaba de 350 líneas: partidas y capturas están ahora en `app_states.cpp`.
- Agentes: 2 encargos (`r10a`).

### Fase 5: controles

- Ajustes > Controles y Atajos: se reasigna pulsando la tecla o el botón (Esc cancela, Supr quita, caduca a los 5 s). Teclado para el jugador 2, intercambiar mandos, zona muerta, velocidad del turbo y permitir direcciones opuestas (se siguen bloqueando por defecto; la opción no hacía efecto hasta la corrección de la fase 6, porque la consola volvía a filtrarlas).
- Los atajos de mando son combinaciones de hasta dos botones, con gatillos. Esc siempre abre el menú.
- `config.ini` suma `[teclado2]`, `[controles]`, `[atajos]` y `[atajos_mando]`; «ninguno» significa sin asignar.
- Corregido en la revisión: las combinaciones con LT o RT no se volvían a leer, la captura admitía más de dos botones y una tecla suelta le quitaba la caducidad, y RePág/AvPág dejaron de pasar página.
- Agentes: 3 encargos (`r11a`, `r11b`).

### Fase 6: rendimiento y extras

- El núcleo pasa de unas 5 veces el tiempo real a 6,5-8 veces (de 292-349 a 386-485 cuadros por segundo con `headless`, según el juego). La meta de 10 veces no se alcanzó.
- Cambios: compilación con `/Ob3`; los sprites de cada línea se componen una vez; la PPU decide primero la línea; la APU solo recalcula la mezcla cuando cambia un canal; menos divisiones en los mappers.
- La imagen (1190 cuadros de 5 juegos, con y sin límite de sprites) y el WAV son idénticos a los de antes.
- PGO daría otro 20-27 % (470-606). No se integra: habría que entrenar `NesEmu.exe` al compilar con una ROM que el repositorio no trae.

Extras, sobre la misma base (estado sin imagen, volumen por canal y Game Genie en el núcleo):

- Rebobinado (R o LT+RT) a doble velocidad: un estado cada dos cuadros, hasta 2 minutos. De fábrica 30 s, unos 20 MB.
- Avance rápido de 2x a 8x. Antes iba sin límite; ahora es un multiplicador y de fábrica es 4x. Cámara lenta al 25, 50 o 75 % (Q), cuadro a cuadro (F) y adelanto de 0 a 2 cuadros.
- Trucos Game Genie en el menú de pausa, un archivo por juego en `Trucos`.
- Audio: silencio, elegir la salida, volumen por canal, y la latencia se aplica al momento.
- El desplegable que escribió un agente leía fuera de su arreglo y cerraba el programa al abrir Ajustes > Emulación. Corregido.
- La autoprueba admite `tecla*N` (mantener), los gatillos e imprime el cuadro de la consola. Con eso: el rebobinado vuelve atrás, cada F avanza un cuadro, con adelanto 2 la imagen es idéntica a la de dos cuadros después, y el código se añade, apaga y quita con el mando.
- Sin probar: el ritmo de la cámara lenta en la ventana (lo pone el ciclo principal) y un mando físico.

### Fase 7: más mappers

- Nuevos: 5 (MMC5), 9 y 10 (MMC2 y MMC4), 69 (Sunsoft FME-7), 71 (Camerica) y 206 (Namco 108). Con los de antes son 14.
- El núcleo gana ganchos que casi ningún cartucho usa: reloj por ciclo de CPU (FME-7), nametables propias, aviso de línea y de fase de sprites (MMC5) y lectura de CHR sin efectos, para que los sprites sin límite no muevan el pestillo del MMC2.
- La imagen de Mega Man 4 y SMB3 no cambia (mismo hash). La emulación cuesta un 2-4 % más, medido contra el commit anterior compilando los dos igual.
- El código que escribió un agente para 71, 206 y 69 tenía tres errores: el FME-7 nunca cambiaba de banco la CHR, los comandos 8 a 11 escribían en el registro equivocado (el 11, fuera del arreglo) y cargar un estado no restauraba los bancos del 206 ni del 69. Corregidos; las pruebas nuevas los cazan.
- Pruebas: `tests/mapper_tests.cpp` (ROMs con los bancos numerados) dentro de `app_tests`. El MMC5, además, con sus ROMs de prueba: ExRAM ejecutable y bancos de CHR salen como se espera y guardar/cargar es determinista. `mmc5test` (la primera) dibuja sus diez franjas, pero no hay imagen de referencia.
- Sin hacer: sonido extra del MMC5 y del FME-7, y la pantalla partida del MMC5.
- Sin probar: ningún juego comercial de estos mappers. Para 9, 10, 69, 71 y 206 no hay ROMs de prueba en la carpeta.
