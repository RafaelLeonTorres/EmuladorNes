codigo=0 cortado=false turnos=27 segundos=1156 error=false

Archivo creado: `src/app/ui/slots.cpp` (único cambio; ningún archivo existente modificado).

**Decisiones**
- Estilo de ventana copiado de `pause.cpp`: fondo oscurecido, centrado con `ImGuiCond_Always`, flags `NoDecoration | NoMove | NoSavedSettings | AlwaysAutoResize`, sin `SetNextWindowSize`.
- Miniaturas en `g_thumbs` (estático, `nullptr` = vacía); se recargan al aparecer la ventana (`IsWindowAppearing`) y las libera `releaseThumbnails()` (ya la llama `ui.cpp:48`).
- La carta pulsada se guarda en `chosen` y se actúa tras el bucle, para no cambiar de pantalla mientras ImGui sigue dibujando.
- Textos "Ranura N" / fecha / "Vacía" con color de texto normal mediante un helper `slotText` (PushStyleColor + `TextUnformatted`): así la carta seleccionada no les cambia el color y no hay avisos de formato con /W4 en cadenas literales.
- Cuadrícula 5×2 con `SameLine()` salvo tras la 5.ª; foco inicial en `app.slot`; botón "Deshacer última carga" solo si `!slotsSaving && canUndoLoad()`.

**Dudas**
- No compilo ni ejecuto (no puedo). El coordinador debería verificar el aviso de formato en `ImGui::Text("Ranura %d", n)` con /W4: MSVC normalmente no lo emite, pero el helper lo evita igualmente.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

