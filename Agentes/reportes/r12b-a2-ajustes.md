codigo=0 cortado=false turnos=14 segundos=481 error=false

**Reporte**

- Archivo creado: `src/app/ui/settings_extra.cpp` (82 líneas) con `drawAudioTab` y `drawEmulationTab` en `namespace nes::ui`, según el encargo.
- Audio: volumen copiado tal cual, combo de salida con `reopenAudio()` al cambiar, latencia con `IsItemDeactivatedAfterEdit()`, y cinco deslizadores por canal que llaman a `applyAudio()` solo si cambian.
- Emulación: los cuatro combos buscan el índice del valor actual en su tabla; "Rebobinado" llama además a `applyRewind()`. Las cadenas van concatenadas (`"2x\0" "3x\0" …`) para evitar escapes octales, como pedía el encargo.
- Añadí `<cstddef>` por `std::size_t` en el índice de `channelVolume`; el resto son las cabeceras indicadas.
- No compilé ni ejecuté (no puedo). Sin avisos visibles bajo `-Wall -Wextra` en mi revisión; `AudioOut` llega vía `app.h`.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

