# Emulador de NES: plan

24 de diciembre de 2026. Claude coordina, diseña, compila y valida. Dos agentes locales (modelo **Potente**, Qwen3.8-Flash-Next 125B en Strata) escriben el código.

## 1. Objetivo

Un programa de Windows que:

1. Abra `Roms\Megaman4.nes` y se pueda jugar con imagen, sonido y velocidad correctos.
2. Funcione con un **mando Xbox sin configurar nada**, también si se conecta con el programa abierto.
3. Responda rápido al control: la latencia es un requisito, no un extra.
4. Tenga lo básico de un emulador: elegir ROM, pantalla completa, pausa, reinicio, guardar y cargar estado, y partidas con batería.

Fuera de alcance por ahora: PAL, Famicom Disk System, sonido extra de cartuchos japoneses, juego en red, trucos y depurador.

## 2. Lenguaje: C++20

| Opción | A favor | En contra |
|---|---|---|
| **C++20 (elegido)** | Rendimiento y latencia predecibles, sin recolector de basura. Mesen, referencia en precisión, tiene su núcleo en C++. SDL3 (mandos, audio, video) se usa directo. Un `.exe` sin instalar nada | Hay que cuidar la memoria: se resuelve con `std::array`/`std::vector`, sin `new` manual, y pruebas con sanitizadores |
| Rust | Mismo rendimiento y más seguridad. Hay emuladores precisos en Rust | SDL3 se usa a través de enlaces de terceros. Los componentes de una NES se referencian entre sí, y el modelo de propiedad complica ese diseño. Más riesgo de errores de compilación con modelos locales |
| C# | Lo conoces por .NET y alcanza de sobra para una NES | El recolector puede causar pausas en audio y video; el ejecutable es más pesado |

Tu intuición era correcta. Una NES es ligera para una PC actual, así que decide la latencia, el acceso directo a SDL3 y las referencias disponibles, no la velocidad pura.

**Bibliotecas:** solo SDL 3.4.22 (licencia zlib), la versión estable más reciente al hacer este plan. Trae mandos Xbox con botones ya identificados, conexión en caliente, audio y video.

## 3. La ROM de prueba

`Megaman4.nes`: 524 304 bytes = 16 de cabecera + 512 KB de programa. **Mapper 4 (MMC3)**, sin CHR-ROM (usa 8 KB de **CHR-RAM**), sin batería. Implica:

- Hace falta el MMC3 completo: bancos de 8 KB, cambio de mirroring e IRQ por línea.
- Los gráficos se copian a CHR-RAM en marcha: un error en `$2006/$2007` se ve de inmediato.
- Si la IRQ del MMC3 falla, la barra de estado o los fondos divididos tiemblan.

## 4. Datos de hardware que mandan en el diseño

- **Reloj NTSC:** CPU a 1 789 773 Hz. La PPU avanza 3 puntos por ciclo de CPU: 341 puntos × 262 líneas, 60.0988 cuadros/s. Con el dibujo activo, los cuadros impares tienen un punto menos.
- **CPU 2A03:** un 6502 sin modo decimal. Cada ciclo es una lectura o una escritura, incluidas las «falsas». La interrupción se decide al final del penúltimo ciclo de cada instrucción.
- **PPU 2C02:** registros internos `v`, `t`, `x`, `w`. VBlank empieza en la línea 241, punto 1, y se limpia en la línea 261, punto 1.
- **MMC3:** su contador avanza cuando la línea A12 de la PPU sube tras estar baja al menos 3 ciclos de CPU. Si el contador es 0 o hay recarga pendiente, toma el valor de `$C000`; si no, resta 1. Al quedar en 0 con IRQ activa, interrumpe.
- **OAM DMA:** 513 o 514 ciclos. **DMC DMA:** 3 o 4 ciclos. Solo detienen a la CPU en un ciclo de lectura.
- **APU:** 2 pulsos, triángulo, ruido y DMC, con mezcla no lineal.

## 5. Arquitectura

```
src/core/   No conoce Windows ni SDL. Se prueba sin pantalla.
  common.h        tipos y StateIO (guardar/cargar estado)
  cpu.*           6502 con instrucciones no oficiales
  mapper.h        interfaz de mappers
  cartridge.*     lectura de iNES y creación del mapper
  mappers.cpp     NROM(0) MMC1(1) UxROM(2) CNROM(3) AxROM(7) Color Dreams(11) GxROM(66)
  mmc3.cpp        MMC3(4)
  ppu.*           video, punto por punto
  apu.*           sonido
  resampler.*     de 1.79 MHz a 48 kHz sin ruido de aliasing
  nes.*           une todo: mapa de memoria, reloj, DMA y controles
src/app/    La aplicación
  config.*        config.ini
  input.*         mando Xbox y teclado
  audio.*         salida de audio con corrección de ritmo
  menu.*          lista de ROMs manejable con el mando
  main.cpp        ventana y ciclo principal
tests/      Ejecutor sin pantalla para las ROMs de prueba y capturas
```

**Regla del reloj:** la CPU no lleva la cuenta de nadie. Cada lectura o escritura de la CPU pasa por `Nes`, que avanza PPU, APU y mapper ese ciclo. Así todo queda sincronizado por construcción.

**Latencia baja:**

- Los controles se leen justo antes de emular cada cuadro, y el cuadro se muestra enseguida.
- El ritmo lo marca un reloj de precisión a 60.0988 Hz, sin cola de cuadros.
- El audio usa un búfer corto (~40 ms) y ajusta su velocidad hasta ±0.5 % para no cortarse, en lugar de frenar la emulación.

## 6. Controles por defecto

| NES | Mando Xbox | Teclado |
|---|---|---|
| Cruceta | Cruceta o palanca izquierda | Flechas |
| A | A | X |
| B | X | Z |
| Turbo A / Turbo B | B / Y | S / A |
| Start | Menú | Enter |
| Select | Vista | Shift derecho |

| Función | Mando Xbox | Teclado |
|---|---|---|
| Elegir ROM | LB + RB | Esc |
| Avance rápido (mantener) | RT | Tab |
| Guardar / cargar estado | LT + RB / LT + LB | F5 / F8 |
| Pausa / reiniciar | — | P / F2 |
| Pantalla completa | — | F11 o Alt+Enter |

NES A y B quedan en A y X de Xbox porque tienen la misma posición relativa: B a la izquierda, A a la derecha. Todo se cambia en `config.ini`. Un segundo mando es el jugador 2.

## 7. Reparto

| | Agente 1: «la consola» | Agente 2: «imagen, sonido y aplicación» |
|---|---|---|
| Ronda 1 | `cpu.cpp` | `ppu.cpp` |
| Ronda 2 | `cartridge.cpp`, `mappers.cpp`, `mmc3.cpp` | `apu.cpp`, `resampler.cpp` |
| Ronda 3 | `nes.cpp` (memoria, DMA, controles) | `config`, `input`, `audio`, `menu`, `main.cpp` |
| Después | Corregir lo que falle en sus archivos | Corregir lo que falle en sus archivos |

- Claude entrega los `.h` ya escritos: son el contrato y los agentes no los cambian. Si uno está mal, lo dicen en su reporte.
- Cada agente tiene archivos propios, así que no se pisan.
- Los modelos tienen 64K de contexto: cada encargo es corto, completo e indica qué leer.
- Los agentes no ejecutan comandos. Claude compila y prueba, y devuelve los fallos con el dato exacto (prueba, valor esperado y obtenido).
- Si un agente falla tres veces en lo mismo, lo corrige Claude y queda anotado en la bitácora.

## 8. Ciclo de desarrollo y criterios de salida

| Fase | Qué se hace | Se aprueba cuando |
|---|---|---|
| 1. Requisitos | Este documento | Está escrito antes de programar |
| 2. Diseño | Contratos `.h` y ejecutor de pruebas | Compilan |
| 3. Construcción | Rondas 1 a 3 | Compila sin avisos con `-Wall -Wextra` |
| 4. Pruebas de componentes | ROMs de prueba (abajo) | Pasan las obligatorias |
| 5. Integración | Mega Man 4 sin pantalla, con controles simulados | Título, selección de jefe y nivel se ven bien en capturas |
| 6. Revisión | Sanitizadores de memoria, ROMs dañadas, guardar y cargar estado | Sin errores; cargar un estado da el mismo resultado cuadro por cuadro |
| 7. Aceptación | El `.exe` en tu PC, con tu mando | Lo confirmas tú |

**Pruebas obligatorias**

| Parte | ROMs |
|---|---|
| CPU | `nestest` (comparado línea por línea con su registro), `instr_test-v5`, `instr_timing`, `cpu_dummy_reads`, `cpu_dummy_writes` |
| Interrupciones | `cpu_interrupts_v2` |
| PPU | `ppu_vbl_nmi`, `sprite_hit_tests`, `sprite_overflow_tests`, `ppu_open_bus`, `ppu_read_buffer`, `oam_read` |
| APU | `apu_test`, `blargg_apu_2005.07.30`, `dmc_dma_during_read4`, `sprdma_and_dmc_dma` |
| MMC3 | `mmc3_test_2` (la 5 u 6 es de una variante del chip: solo puede pasar una) |

Son de la comunidad NESdev. Se usan en el entorno de pruebas y no se copian a tu carpeta.

## 9. Riesgos

| Riesgo | Qué se hace |
|---|---|
| Un modelo local inventa detalles del hardware | Los encargos llevan los datos exactos y las ROMs de prueba deciden, no el reporte del agente |
| El MMC3 depende del orden exacto de lecturas de la PPU | La PPU avisa cada dirección al mapper y el MMC3 filtra A12 |
| Audio con cortes o que se atrasa | Corrección de ritmo y medición del búfer |
| Windows avisa que el `.exe` no está firmado | Es normal en un programa propio; se incluye el código y cómo compilarlo |
| No puedo tocar un mando físico desde aquí | Se prueba con uno virtual y tú haces la prueba final |

## 10. Entregables

`NesEmu.exe` y `SDL3.dll`, `config.ini`, `src\`, `tests\`, `CMakeLists.txt`, `README.md` y `BITACORA.md` (qué hizo cada agente, qué falló y cómo se corrigió).

## Fuentes

- NESdev Wiki: [MMC3](https://www.nesdev.org/wiki/MMC3), [DMA](https://www.nesdev.org/wiki/DMA), [pruebas para emuladores](https://www.nesdev.org/wiki/Emulator_tests), [submappers](https://www.nesdev.org/wiki/Submapper)
- ROMs de prueba: https://github.com/christopherpow/nes-test-roms
- Mesen (C++): https://github.com/libretro/Mesen
- Emuladores en Rust considerados: https://github.com/mikai233/nesium y https://github.com/lukexor/tetanes
- SDL3: https://github.com/libsdl-org/SDL/releases y su [API de mandos](https://wiki.libsdl.org/SDL3/CategoryGamepad)
- Latencia y ritmo de audio: [investigación de Libretro](https://forums.libretro.com/t/an-input-lag-investigation/4407) y [control dinámico de velocidad](https://docs.libretro.com/development/cores/dynamic-rate-control/)
