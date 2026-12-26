codigo=0 cortado=false turnos=11 segundos=1456 error=false

## Reporte

**Archivos:** `src/app/app.cpp` y `src/app/config.cpp`, reescritos completos según el encargo. Ningún `.h` tocado.

**Decisiones en app.cpp:**
- `openRom` normaliza a absoluta con `std::filesystem::absolute(...).lexically_normal()` y usa `full` en lectura, `romPath`, `config.lastRom` y biblioteca. Antes de cargar ya llama a `saveProgress()` (con el `romPath` anterior intacto).
- En `handleActions`, el `if (askExit) return;` va tras atender `a.fullscreen`, como se pidió; el caso Games queda solo con la vuelta a Playing.
- `removeFolder` borra con `erase(begin + static_cast<std::ptrdiff_t>(index))`.
- `saveAutoCover` reutiliza un único `std::error_code` para `exists` y `create_directories`; si `SDL_CreateSurfaceFrom` falla, sale sin crear archivo.
- `kScreenW/kScreenH` llegan vía `nes.h` → `core/common.h`; el formato 0xFFRRGGBB del framebuffer encaja con XRGB8888 (little-endian), así que la portada sale con el color correcto.

**Decisiones en config.cpp:**
- `romFolders.clear()` antes del bucle; `carpeta` admite varias líneas (push_back).
- En `[general]` se escriben también `confirmar_salida` y `al_abrir`; después viene la sección nueva `[biblioteca]` con `vista`, `orden` y una línea `carpeta` por carpeta.

**Dudas:**
- El lambda del diálogo es una función sin captura convertible a `SDL_FolderDialogCallback` (firma `int(void*, const char* const*, int)`); el encargo la devuelve `void`, así que confío en esa firma del SDL3 que usa el proyecto.
- No compilé ni ejecuté: lo releí pero queda pendiente la verificación del coordinador.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

