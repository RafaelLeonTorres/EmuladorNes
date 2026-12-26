codigo=0 cortado=false turnos=7 segundos=615 error=false

**Reporte**

- Archivos creados: `src/app/ui/ui.cpp` y `src/app/video.cpp`, ambos según el encargo, sin tocar los `.h`.
- `ui.cpp`: estilo y fuente tal cual; `std::filesystem::exists` con `error_code` para no lanzar excepciones si la ruta falla. No escribí `drawPauseMenu` ni `drawSettings`.
- `video.cpp`: cálculo del rect de destino en `double` y conversión a `SDL_FRect` con `static_cast<float>`; uso `SDL_GetCurrentRenderOutputSize` (no su variante with `"...WithScale"`) para trabajar en coordenadas lógicas del renderer.
- Sin `new`/`delete`, sin excepciones; todo en `nes` / `nes::ui`.
- No compilado ni probado aquí: lo verificará el coordinador. Duda menor: asumo que los `.cpp` se compilan con los includes de `imgui` y SDL3 accesibles desde la configuración del proyecto (no lo pude comprobar).

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

