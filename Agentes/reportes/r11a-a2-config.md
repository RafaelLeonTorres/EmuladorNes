codigo=0 cortado=false turnos=8 segundos=745 error=false

Hecho. `src/app/config.cpp` (336 líneas) actualizado con Edit; ningún `.h` tocado.

- **Nuevas secciones en `load`**: `[controles]` (intercambiar_mandos, turbos_por_segundo aceptando solo 10/15/20/30, direcciones_opuestas), `[teclado2]`, `[atajos]` y `[atajos_mando]` con `kHotNames`.
- **"ninguno"**: al leer deja `SDL_SCANCODE_UNKNOWN`, `SDL_GAMEPAD_BUTTON_INVALID` o combo 0 (también en `[teclado]` y `[mando]`); al escribir, si el nombre viene vacío o nullptr se escribe `ninguno`.
- **Funciones en el anónimo**: `comboText` (gatillos primero con `kPadLT`/`kPadRT`, luego botones 0..SDL_GAMEPAD_BUTTON_COUNT-1 con `padBit`) y `parseCombo` (separa por `+`, trim+lower; nombre inválido → false sin tocar `out`). Los gatillos se capturan antes de preguntar a SDL, ya que `SDL_GetGamepadButtonFromString` no los conoce.
- **Save**: escribe `[teclado2]`, `[controles]`, `[atajos]` y `[atajos_mando]` con el comentario pedido antes de las claves.

Duda menor: asumo que `SDL_GAMEPAD_BUTTON_COUNT` está disponible vía SDL3 (existe en `SDL_gamepad.h`); si el coordinador ve otro nombre lo cambia. No compilado ni probado aquí.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

