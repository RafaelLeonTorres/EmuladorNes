codigo=0 cortado=false turnos=8 segundos=355 error=false

## Reporte

**Archivos creados:** `src/app/config.cpp` y `src/app/audio.cpp`, ambos según el encargo.

**Decisiones:**
- `config.cpp`: helpers locales en anonymous namespace (`lower`, `trim`, `parseInt` con `std::from_chars` validando consumo completo, `parseBool` acepta si/no/1/0/true/false). Sección y clave en minúsculas; valor intacto. Números con `std::clamp`. Ruta UTF-8 vía `std::filesystem::path(std::u8string(...))`.
- Tabla de diez nombres (`a…turbo_b`) compartida por `[mando]` y `[teclado]`. En save, `SDL_GetGamepadStringForButton`/`SDL_GetScancodeName` protegidos contra nullptr.
- `audio.cpp`: `silence` como función local; usa `AudioOut::kRate` porque está fuera de la clase. Orden en reanudar: silencio primero y luego resume, tal como indica el encargo.

**Dudas:**
- No se incluyeron `_private.inc`: ninguno de los dos necesitaba miembros extra; todo cabe en lo declarado en los `.h`.
- `save` escribe con `\n` (modo binary); si el coordinador prefiere CRLF explícito sería un cambio mínimo.
- Sin compilar ni probar, como está indicado.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

