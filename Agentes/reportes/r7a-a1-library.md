codigo=0 cortado=false turnos=14 segundos=757 error=false

Reporte:

- `src/core/cartridge.cpp`: extraída `parseRomHeader` (misma lógica y mensajes que antes, incluida `expBytes` para NES 2.0); `loadCartridge` la llama y mantiene validación de largo, copia PRG/CHR/trainer y creación del mapper sin cambios; nueva `mapperSupported` con CartData mínimo. El resto intacto.
- `src/app/library.cpp`: `scan` con `recursive_directory_iterator` + `increment(ec)` sin excepciones, solo `.nes` normales sin mayúsculas, cabecera leída con ifstream (16 bytes), tamaño con `file_size(p, ec)`, problemas por mapper no compatible o "Archivo incompleto", orden por nombre en minúsculas y ruta de desempate. `apply`, `loadData` (from_chars, ignora líneas mal formadas), `saveData` (writeFileSafe, cabecera "# biblioteca"), `toggleFavorite` y `recordPlay`.
- Decisiones: la ruta del TSV es el último campo y admite tabuladores dentro; `ec.clear()` tras cada `increment` para no herrear el estado en `is_regular_file`/`file_size`; repetidos se descartan por path exacto.
- Dudas: ninguna sobre los `.h`. No compilado ni probado aquí (asumido: lo hace el coordinador).

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

