<!-- pensar: 0 -->
# Encargo: APU y conversión de audio

`apu_private.inc` ya tiene un primer borrador tuyo: léelo y complétalo o reemplázalo. No expliques nada antes de escribir.

Lee `src/core/common.h`, `src/core/apu.h` y `src/core/resampler.h`. Escribe cuatro archivos:

1. `src/core/apu_private.inc`: estructuras de los canales y ayudantes privados.
2. `src/core/apu.cpp`.

Además, un arreglo en `src/core/ppu.cpp` con Edit: en la tabla de colores la condición es `(i & 0x0F) < 0x0E`, no `i < 0x0E`.
3. `src/core/resampler_private.inc` (empieza con `private:`).
4. `src/core/resampler.cpp`.

## APU: `tick()` = un ciclo de CPU

Lleva un contador de ciclos `cycle_`. El temporizador del triángulo, el del ruido y el del DMC avanzan cada ciclo; los de los pulsos, solo en ciclos impares.

**Tabla de longitudes:** 10,254,20,2,40,4,80,6,160,8,60,10,14,12,26,14,12,16,24,18,48,20,96,22,192,24,72,26,16,28,32,30.

**Pulsos ($4000-$4003, $4004-$4007):** ciclo de trabajo `01000000, 01100000, 01111000, 10011111`. $4000: DDLC VVVV. $4001: EPPP NSSS. $4003: carga longitud (si está activado), bits altos del periodo, reinicia la secuencia y la envolvente. El temporizador recarga con periodo y al llegar a 0 avanza la secuencia. Silencio si longitud 0, periodo < 8, u objetivo del barrido > 0x7FF (aunque el barrido esté apagado). El barrido del pulso 1 resta un extra de 1 (complemento a uno); el pulso 2 no.

**Triángulo ($4008, $400A, $400B):** secuencia 15..0, 0..15. Contador lineal con bandera de recarga; el bit 7 de $4008 es control y detiene la longitud. Avanza solo si longitud y contador lineal son > 0. Si el periodo es < 2, no avances la secuencia (evita un tono ultrasónico). Al detenerse conserva su último valor.

**Ruido ($400C, $400E, $400F):** registro de 15 bits que empieza en 1; realimentación bit 0 XOR bit 1 (o bit 6 si el modo está activo). Periodos en ciclos de CPU: 4,8,16,32,64,96,128,160,202,254,380,508,762,1016,2034,4068.

**DMC ($4010-$4013):** periodos en ciclos de CPU: 428,380,340,320,286,254,226,214,190,160,142,128,106,84,72,54. $4010: bit 7 IRQ (si se apaga, limpia `dmcIrq_`), bit 6 repetir. $4011: nivel de 7 bits. $4012: dirección 0xC000 + v * 64. $4013: longitud v * 16 + 1. La unidad de salida tiene registro de 8 bits, contador de bits y bandera de silencio; al terminar 8 bits toma el búfer si está lleno. Sube o baja el nivel en 2 sin salir de 0..127. `dmcRequest()` = búfer vacío y bytes restantes > 0 (y cuando el DMC se acaba de activar por $4015, espera 2 o 3 ciclos: 2 si `cycle_` es par, 3 si es impar). `dmcDeliver`: llena el búfer, avanza la dirección (después de $FFFF sigue $8000) y descuenta; al llegar a 0: repite, o activa `dmcIrq_` si la IRQ está habilitada.

**$4015 escritura:** bits 0-3 activan canales (al desactivar, longitud = 0), bit 4 DMC (si se apaga, bytes restantes = 0; si se enciende y restan 0, reinicia la muestra); siempre limpia `dmcIrq_`. **Lectura:** bits 0-3 longitud > 0, bit 4 bytes restantes > 0, bit 6 `frameIrq_`, bit 7 `dmcIrq_`; después limpia `frameIrq_`.

**Contador de cuadros ($4017):** bit 7 modo de 5 pasos, bit 6 inhibe la IRQ (y limpia `frameIrq_`). La escritura reinicia el contador 3 ciclos después si `cycle_` es par y 4 si es impar; si el bit 7 está puesto, en ese momento genera también un cuarto y una mitad de cuadro. Pasos en ciclos de CPU desde el reinicio:
- Modo 4: 7457 cuarto; 14913 cuarto y mitad; 22371 cuarto; 29828 IRQ; 29829 IRQ + cuarto y mitad; 29830 IRQ y vuelve a 0.
- Modo 5: 7457 cuarto; 14913 cuarto y mitad; 22371 cuarto; 37281 cuarto y mitad; 37282 vuelve a 0.
Cuarto = envolventes y contador lineal. Mitad = longitudes y barridos. La IRQ solo se activa si no está inhibida.

**Detalle de longitudes:** si se escribe la bandera "halt" en el mismo ciclo en que toca una mitad de cuadro, esa mitad usa el valor anterior; y una recarga de longitud en ese mismo ciclo se ignora si el contador no era 0. Impleméntalo aplicando el halt y la recarga al final de `tick()`.

**Encendido:** $4017 = 0, `cycle_` = 0, todo en silencio.

**Mezcla (`output`)**, con tablas precalculadas en el constructor:
`pulso = 95.88 / (8128 / (p1 + p2) + 100)`; `tnd = 159.79 / (1 / (t / 8227 + n / 12241 + d / 22638) + 100)`; 0 si el denominador es 0. Para ser rápido usa `pulseTable[31]` y `tndTable[203]` con `3*t + 2*n + d` y la fórmula `163.67 / (24329 / i + 100)`.

`serialize`: todo el estado.

## Resampler

Entrada de 1 789 773 Hz, salida de unos 48 000 Hz. Dos etapas, para que `push` sea barata:

1. Promedia grupos de 8 muestras (223 722 Hz) y guarda el resultado en un búfer circular de 256 floats (índice & 255).
2. Por cada muestra intermedia avanza una fase; cuando toca una muestra de salida, aplica un filtro sinc con ventana Blackman de 64 coeficientes, con corte en 18 kHz, interpolando linealmente entre 64 fases precalculadas. Normaliza cada fase para que sus coeficientes sumen 1.

Después aplica a la salida un filtro que quita la componente continua (paso alto de primer orden a unos 37 Hz) y un paso bajo suave a 14 kHz, como la consola. Multiplica por 1.6 y limita a -1..1. `setRate` solo cambia el paso de la fase. `clear` borra historial y cola.

Se probará con apu_test, blargg_apu_2005.07.30, dmc_dma_during_read4 y midiendo la cantidad exacta de muestras y el ruido de aliasing.
