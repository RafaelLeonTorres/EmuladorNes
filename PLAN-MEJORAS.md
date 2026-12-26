# Emulador NES: plan de mejoras

26 de diciembre de 2026. Mismo reparto que en `PLAN.md`: Claude diseña, compila y prueba; los dos agentes locales (modelo Potente) escriben el código.

## 1. Objetivo

Un emulador que se use como DuckStation: abre en una biblioteca con todos tus juegos, eliges uno con el mando o el ratón y, durante el juego, tienes un menú para guardar, cargar y ajustar. Con escalado de imagen configurable y las opciones que se esperan de un emulador.

## 2. Cómo está hoy

| Tema | Estado |
|---|---|
| Juego | Mega Man 4 carga. Mando Xbox y teclado, pausa, reinicio, pantalla completa, avance rápido |
| Lista de juegos | Solo texto, sin portadas ni datos |
| Guardado | Un estado por juego (`Partidas\<juego>.estado`) y la batería `.sav` |
| Video | Ventana a escala 1-6, aspecto TV o cuadrado, suavizado lineal |
| Mappers | 0, 1, 2, 3, 4, 7, 11 y 66 |
| Compilación | El núcleo compila con Visual Studio, con avisos en `ppu.cpp` y `resampler.cpp`. La prueba de estados guardados pasa |
| Velocidad | Unas 5 veces el tiempo real en tu Ryzen 7 5800X3D. El avance rápido no puede pasar de ahí |

Antes de agregar funciones hay que resolver esto:

- **La carpeta no está en git.** Si un agente rompe algo, no hay a qué volver.
- **No hay registro de pruebas.** `BITACORA.md`, que el README menciona, no existe, y no encontré las ROMs de prueba en el disco.
- **No encontré SDL3 de desarrollo**, necesario para compilar la aplicación.
- **El estado guardado pesa 269 KB** porque incluye la imagen (246 KB). Sin ella baja a unos 23 KB, lo que permite rebobinar.

## 3. Con qué se hace la interfaz

| Opción | A favor | En contra |
|---|---|---|
| **Dear ImGui (recomendada)** | Licencia MIT, va dentro del proyecto, funciona sobre SDL3, se maneja con mando, teclado y ratón, trae tablas, pestañas y deslizadores. DuckStation la usa en su modo de pantalla completa | Hay que darle estilo para que no parezca una herramienta de programador |
| Interfaz propia sobre SDL | Aspecto a la medida | Hay que programar listas, ratón, deslizadores y captura de teclas: mucho más código y más errores |
| Qt (lo que usa DuckStation en escritorio) | Aspecto de programa de Windows | SDK enorme, licencia LGPL, compilación compleja |

## 4. Pantallas

### Biblioteca (al abrir)

```
 Juego   Ver   Ajustes   Ayuda                        [ Buscar... ]
 -----------------------------------------------------------------
  [portada]      [portada]      [portada]      [portada]
  Mega Man 4     ...
  * favorito
 -----------------------------------------------------------------
  Mega Man 4   ·  Mapper 4  ·  última vez: hoy  ·  2 h 15 min
  A Jugar    X Opciones    Y Favorito    LB/RB Lista o cuadrícula
```

- Vista de lista o de cuadrícula, búsqueda, orden y favoritos.
- Carpetas de juegos que tú agregas con el diálogo de Windows.
- Portadas en `Portadas\<nombre del juego>.png`. Si no hay, una captura automática.
- Un juego con mapper no compatible aparece marcado, con el motivo.

### Menú de pausa (Esc o LB+RB)

Continuar, Guardar estado, Cargar estado, Reiniciar, Captura, Trucos, Ajustes, Biblioteca y Salir.

Cambia una costumbre: hoy LB+RB abre la lista de juegos; pasará a abrir este menú.

### Guardado

- 10 ranuras con miniatura, fecha y hora. F5 y F8 guardan y cargan la actual; F6 y F7 cambian de ranura.
- Deshacer la última carga.
- Guardado automático al salir y "continuar donde lo dejaste".
- Tu `.estado` actual aparece en la ranura 1. La batería `.sav` no cambia.

## 5. Ajustes

| Pestaña | Opciones |
|---|---|
| General | Pantalla completa al abrir, pausar al perder el foco, abrir en la biblioteca o en el último juego, confirmar al salir |
| Video | Escalado (sección 6), paleta (integrada o archivo `.pal`), quitar el límite de 8 sprites por línea (menos parpadeo), mostrar FPS |
| Audio | Volumen, silencio, latencia, dispositivo, volumen por canal (2 pulsos, triángulo, ruido, DMC) |
| Controles | Remapear pulsando el botón, teclado del jugador 2, qué mando es J1 o J2, zona muerta, velocidad del turbo, permitir arriba+abajo |
| Atajos | Todos configurables, en mando y teclado |
| Emulación | Velocidad del avance rápido, duración del rebobinado, run-ahead (quita 1 o 2 cuadros de retardo) |
| Carpetas | Juegos, partidas, capturas, portadas |

## 6. Escalado

La NES no tiene una resolución interna que subir, como PlayStation: la imagen es siempre de 256×240 y el escalado decide cómo se amplía.

- Tamaño: múltiplo entero (sin píxeles disparejos), ajustar a la ventana o estirar.
- Proporción: televisor (píxel 8:7), 4:3 o píxel cuadrado.
- Recorte de bordes, donde muchos juegos dejan basura.
- Filtro: píxel exacto, nítido suave (entero y luego lineal) o lineal.
- Efectos: líneas de televisor, máscara CRT, Scale2x y Scale3x.
- La interfaz respeta la escala de Windows (125 %, 150 %).

Nada de esto necesita shaders. Un CRT con curvatura queda en los opcionales.

## 7. Fases

Cada fase termina compilando sin avisos, con las pruebas igual o mejor y con su commit.

| Fase | Contenido | Lista cuando |
|---|---|---|
| 0. Base segura (Claude, sin agentes) | `git init` sin ROMs ni partidas, script de compilación, SDL3 y ROMs de prueba, resultados en `BITACORA.md`, quitar avisos | Compila sin avisos y las pruebas quedan anotadas |
| 1. Interfaz base | Dear ImGui, partir `main.cpp` en pantallas, menú de pausa, ajustes nuevos sin perder tu `config.ini` | Se juega igual que hoy, sin más retardo |
| 2. Biblioteca | Carpetas, lista y cuadrícula, portadas, datos por juego | Abres cualquier juego con mando o ratón |
| 3. Guardado | Ranuras, miniaturas, auto-guardado, deshacer, capturas con F12 | Tu estado actual carga desde la ranura 1 |
| 4. Video | Escalado de la sección 6, paletas, límite de sprites | Cada modo se ve bien en capturas |
| 5. Controles | Remapeo, jugador 2, atajos | Los cambios siguen ahí al volver a abrir |
| 6. Funciones | Optimizar el núcleo (meta: 10 veces el tiempo real), avance ×2 a ×8, cámara lenta, cuadro a cuadro, rebobinado, run-ahead, trucos Game Genie, volumen por canal | Las pruebas dan lo mismo que antes de optimizar |
| 7. Más juegos | Mappers 9 (Punch-Out), 10, 69, 71, 206 y 5 (Castlevania III, el más difícil) | Arrancan en tu PC |

## 8. Opcionales que no recomiendo por ahora

PAL, Famicom Disk System, sonido extra de cartuchos japoneses, juego en red, RetroAchievements, descarga automática de portadas (enviaría los nombres de tus juegos a un tercero), shaders CRT por GPU y Four Score.

El Zapper con el ratón es barato: si quieres jugar Duck Hunt, lo subo a la fase 6.

## 9. Cómo trabajarán los agentes

- Tienen 64K de contexto: cada encargo toca uno o dos archivos de menos de 350 líneas.
- No abren el código de Dear ImGui, que no cabe en su contexto: cada encargo trae las llamadas que necesita.
- Yo escribo antes los `.h`, compilo, pruebo y reviso. Lo que falle tres veces lo corrijo yo.
- Referencia: la vez pasada fueron 29 encargos y unas 2,5 h de trabajo de los agentes. Para las fases 1 a 7 calculo unos 40 encargos, es decir, de 3 a 4 h de agentes si rinden igual, más mis rondas de compilación y pruebas.

## 10. Riesgos

| Riesgo | Qué se hace |
|---|---|
| Los agentes se equivocan con las API de SDL3 o ImGui | Encargos con ejemplos y compilación en cada ronda |
| Un formato de estado nuevo inutiliza partidas | Formato con versión, lectura de los `.estado` antiguos y prueba de ida y vuelta |
| Optimizar rompe la precisión | Las ROMs de prueba deciden |
| No puedo probar tu mando físico | Mando virtual en las pruebas y tú haces la prueba final |

## 11. Descargas necesarias

| Archivo | Origen | Tamaño | Para qué |
|---|---|---|---|
| `SDL3-devel-3.4.22-VC.zip` | github.com/libsdl-org/SDL | 17 MB | Compilar la aplicación |
| Dear ImGui 1.93.1 (código) | github.com/ocornut/imgui | 2,4 MB | La interfaz |
| `nes-test-roms` | github.com/christopherpow/nes-test-roms | 6 MB | Las pruebas |
