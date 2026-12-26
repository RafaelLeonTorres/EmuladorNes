codigo=0 cortado=false turnos=3 segundos=153 error=false

Reporte:

- Archivo cambiado: `src/core/apu.cpp` (líneas 194-195), un solo Edit.
- Condición ahora `(addr & 0xFFF8) == 0x4000`, que cubre $4000-$4007 (los dos pulsos) sin aliasing; comentario ajustado a `// $4000-$4007: los dos pulsos`.
- Nada más se modificó. No compilé ni probé (no puedo); el coordinador debe verificar con apu_test.
- Sin dudas: el cambio coincide con el contrato de los `.h` (`writePulse` sigue recibiendo `(addr >> 2) & 1` y `addr & 3`, ahora correcto para ambos pulsos).

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

