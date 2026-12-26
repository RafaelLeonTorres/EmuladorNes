codigo=0 cortado=false turnos=11 segundos=358 error=false

No hay que tocar CMakeLists: el GLOB recoge `src/app/ui/*.cpp` con CONFIGURE_DEPENDS, así que `controls.cpp` entra solo.

## Reporte

- **Archivos**: creado `src/app/ui/controls.cpp` (~190 líneas) y editado `src/app/ui/settings.cpp` (nuevas pestañas "Controles"/"Atajos" tras Audio; ancho 560→640·scale).
- **Decisiones**: el código del encargo se copió tal cual. `keyText` comprueba también `name == nullptr` además de nombre vacío, para evitar UB en `std::string`. En la tabla de atajos `TextUnformatted(kHotRows[i])` va tras `TableSetColumnIndex(0)`, igual que en botones. El bloque Turbo usa las cadenas partidas (`"...\0" "..."`) como indica el encargo para evitar escapes octales.
- **Dudas**: ninguna sobre el contrato; `pending` es estático global en el namespace anónimo, suficiente porque solo hay una instancia de la pantalla de ajustes. No compilado ni probado aquí: queda para el coordinador.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

