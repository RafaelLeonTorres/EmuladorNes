<!-- pensar: 1000 -->
# Encargo: conversión de audio

Lee `src/core/resampler.h` (nada más). Escribe con Write, sin buscar nada antes:

1. `src/core/resampler_private.inc`: empieza con `private:` y declara el estado.
2. `src/core/resampler.cpp`.

## Resampler

Entrada de 1 789 773 Hz, salida de unos 48 000 Hz. Dos etapas, para que `push` sea barata:

1. Promedia grupos de 8 muestras (223 722 Hz) y guarda el resultado en un búfer circular de 256 floats (índice & 255).
2. Por cada muestra intermedia avanza una fase; cuando toca una muestra de salida, aplica un filtro sinc con ventana Blackman de 64 coeficientes, con corte en 18 kHz, interpolando linealmente entre 64 fases precalculadas. Normaliza cada fase para que sus coeficientes sumen 1.

Después aplica a la salida un filtro que quita la componente continua (paso alto de primer orden a unos 37 Hz) y un paso bajo suave a 14 kHz, como la consola. Multiplica por 1.6 y limita a -1..1. `setRate` solo cambia el paso de la fase. `clear` borra historial y cola.

Se probará midiendo la cantidad exacta de muestras y el ruido de aliasing.
