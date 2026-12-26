codigo=0 cortado=false turnos=10 segundos=637 error=false

Comprobé las firmas de `menu.h`/`input.h`; `nes.*`, `audio.*` y los privados coinciden con `app.h`. No compilé (no puedo).

**Reporte**

- `src/app/files.cpp`: `toPath`, `toUtf8`, `stemOf`, `readFile`, `writeFileSafe` copiados tal cual desde `main.cpp`, en `namespace nes` (sin namespace anónimo). Incluye `files.h`, `<fstream>`, `<system_error>`.
- `src/app/app.cpp`: todas las acciones de `App`. `kRomMax` en namespace anónimo. En `openRom` asigno `romPath` tras cargar y antes de leer el `.sav` (así `saveBattery()` usa la ruta anterior); `showScreen` centraliza audio pausado y `waitRelease_`, así que `openRom`/`showGames` lo obtienen indirectamente. `saveState`/`loadState` con guarda `!nes.loaded()` y los mismos avisos; el resto tal cual.
- Duda: `main.cpp` actual sigue definiendo su propio `App` (struct anónima) y no incluye `app.h`; al reorganizarlo otra tarea hará falta que lo cambie, porque tal como está coexisten dos `nes::App`. No lo toqué por indicación.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

