codigo=0 cortado=false turnos=6 segundos=263 error=false

Los tres cambios están aplicados en `src/core/resampler.cpp`:

1. **`buildFilters`** (líneas 21-29): el sinc ahora usa `arg = π·x·2·kCutoff/kInterHz` (corte dividido entre la tasa intermedia) y la ventana de Blackman se centra en `u = x/(kTaps/2)` igual que el sinc, con valor 0 fuera de `-1..1`.
2. **`push`** (líneas 57-61): una sola resta `nextPhase -= 1.0` y la fase se obtiene de `late = nextPhase / phaseStep_`, con clamp a `kPhaseCount - 1` antes de interpolar entre `f0` y `f0+1`.
3. **`drain`** (líneas 79-82): paso alto con `hpR = exp(-2π·37/48000)` y `hp = hpR·(hpPrevOut_ + s - hpPrevIn_)`; eliminado `hpA`.

Reporte:
- Archivo modificado: solo `src/core/resampler.cpp`, código copiado tal cual del encargo.
- No se compiló ni ejecutó (no puedo); revisado manualmente, sin avisos evidentes con `-Wall -Wextra` (los literales dobles en contextos `double` están bien; `static_cast<float>` presente donde toca).
- Duda menor: el comentario de la línea 53 ("cada cruce por 1 emite una muestra") sigue siendo exacto, pero ahora la fase interpolada depende de `phaseStep_`; si `setRate` cambia la tasa en caliente, la posición de la salida cambia de forma discontinua — comportamiento esperado según el diseño, no lo toqué.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

