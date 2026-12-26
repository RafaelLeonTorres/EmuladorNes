codigo=0 cortado=false turnos=6 segundos=1122 error=false

**Resultado:** los dos fallos corregidos en `src/core/cpu_execute.cpp`.

**Detalle:**
1. INC/DEC (`0xC6 D6 CE DE E6 F6 EE FE`, líneas 72–79): las ocho lambdas ahora capturan `this` y llaman `setNZ(r)` sobre el resultado antes de devolverlo.
2. SAX/LAX con Y: agregados `case 0x97`, `case 0xB7`, `case 0xBF` (líneas 198–201) justo antes del `default`, que sigue cubriendo los modos restantes vía `address(bbb, ...)`.

**Reporte:**
- Archivo cambiado: solo `src/core/cpu_execute.cpp` (dos Edits).
- Decisiones: copié el código del encargo tal cual; el comentario en español marca por qué 0x97/B7/BF van aparte.
- Dudas: ninguna. No compilé ni ejecuté (no puedo); el coordinador debe verificar con nestest que INC/DEC y 0x97/B7/BF pasen.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

