codigo=0 cortado=false turnos=22 segundos=719 error=false

**Reporte**

Archivos creados: `src/core/resampler_private.inc` y `src/core/resampler.cpp` (no toqué `.h`, no compilé ni ejecuté).

Decisiones:
- Etapa 1 exacta: grupo de 8 CPU → muestra a kCpuHz/8; el contador fraccional `groupPos_` garantiza que en N ciclos se emitan ⌊N/8⌋ muestras, sin deriva. Fase a paso `outputHz/kInterHz`; cada cruce emite una salida (ratio exacto 48000/223721,59 ≈ 0,2146).
- Filtro: sinc Blackman de 64 taps, corte 18 kHz sobre la tasa intermedia, normalizado por fase; tabla de 65 fases (la 64 es la 0 desplazada) e interpolación lineal entre las dos fases más cercanas a la posición actual. Historial leído hacia atrás desde `writeIdx_` (el anillo conserva las últimas 256 muestras intermedias).
- Salida: paso alto de 1er orden (~37 Hz, forma `y=a(x−x_prev)+y_prev`) + paso bajo suave (~14 kHz), ×1.6 y recorte a −1..1. `setRate` solo ajusta `phaseStep_`; `clear` limpia anillo, grupo, fase y estados de filtro.
- Definí `kPi` en el `.inc` porque `common.h` no la tiene.

Dudas:
- La interpolación entre fases es lineal; si la prueba de aliasing exige más precisión habría que aumentar `kPhaseCount`.
- Asumo que `drain` se llama a tasa fija ~48 kHz (los coeficientes de los filtros post-sales usan 48000 Hz fijos, no `outputHz`).

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

