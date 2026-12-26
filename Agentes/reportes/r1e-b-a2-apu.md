codigo=0 cortado=false turnos=20 segundos=713 error=false

Archivo creado: `src/core/apu.cpp` (~300 líneas), siguiendo el contrato de `apu.h` y `apu_private.inc` sin cambios.

Decisiones:
- Tablas llenadas desde i=1 con la posición 0 en 0; `onesComplement=true` se repone tras `powerOn()` porque reemplaza `pulse_[0]`.
- Todo el código del encargo copiado tal cual, añadiendo solo `static_cast<u8>`/`<u16>` donde una suma o resta podía desbordar (steps, level DMC, period, índices de tabla en `output()` para evitar aviso de promoción).
- `writeRegister`: aliasing correcto para $4000-$4007 con `(addr & 0xFFFC) == 0x4000`; el resto por switch y las demás direcciones ignoradas.
- `readStatus` limpia solo `frameIrq_` al final, como indica el contrato.

Dudas:
1. El sweep del encargo no silencia cuando `sweepPeriod==0` con `sweepOn` y shift≠0 (se queda recargando 0 cada medio cuadro). Lo dejé tal cual; si aparece audio raro en pruebas, es ese el punto a revisar.
2. Asumo que `Nes` llama `dmcDeliver` solo cuando `dmcRequest()` es verdadera; `readStatus` no limpia `dmcIrq_` (lo hace $4015), según el contrato.

No compilé ni ejecuté: requiere verificación del coordinador.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

