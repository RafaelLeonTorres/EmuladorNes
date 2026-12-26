codigo=0 cortado=false turnos=9 segundos=745 error=false

Reporte:

- **Archivo**: `src/app/app.cpp` reescrito completo (≈330 líneas), conservando todo lo que ya hacía.
- **Nuevas funciones** copiadas tal cual: `statePath`, `slotDate`, `savePng`, `closeGame`, `screenshot`; añadidos `#include "saves.h"`, `<cstdio>`, `<utility>` y `kTouchedFrames` en el namespace anónimo.
- **Cambios aplicados**: `openRom` empieza con `closeGame()`, fija `slot`/`undo_`/`touched_`/`resumePending_` antes de `showScreen(Playing)`; `showScreen` desvía a Resume; `saveState`/`loadState` por ranuras con miniatura y undo; `changeSlot` circular con fecha; `resume`, `openSlots`, `undoLoad`; en `handleActions` los casos Slots/Resume y F6/F7/F12; `emulate` marca `touched_` a los 10 s; `saveAutoCover` usa `savePng`.
- **Comprobado**: existen `Actions::prevSlot/nextSlot/screenshot`, `Config::autoSave`, `kScreenW/H`, `u8/u32`; `std::to_string` llega por `<string>` desde app.h. No hay switch con casos sin `break`.
- **Duda menor**: en `resume(false)` no marco `touched_`, así que un reinicio sin jugar no genera automático; lo dejo como indica el encargo.
- Sin compilar ni probar aquí: lo verifica el coordinador.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

