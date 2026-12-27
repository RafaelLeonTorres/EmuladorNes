codigo=0 cortado=false turnos=6 segundos=273 error=false

**Reporte**

- Archivo creado: `src/core/mappers_extra.cpp` (~165 líneas), único Write, ningún archivo existente modificado.
- Clases en namespace anónimo: `Camerica` (71), `Namco108` (206), `Fme7` (69); `makeExtraMapper` al final con los tres casos y nullptr para el resto.
- 71: banco 16 KB en $8000-$BFFF, último fijo en $C000; espejo por bit 4 en $9000-$9FFF.
- 206: pares/imparares con `sel_`, PRG de 8 KB (penúltimo y último fijos), CHR por ranuras de 1 KB; sin IRQ, mirroring el de cabecera.
- 69: comando/valor, $6000-$7FFF con ROM o RAM según bits 6/7 del comando 8, IRQ con contador u16 que al desbordar marca pendiente (se limpia al escribir el comando 13); sonido ignorado. `needsCpuClock` true y `cpuClock` resta antes de comprobar el desborde.
- `serialize` en cada clase: `Mapper::serialize(s)` primero y luego `s.io` de todos los registros propios.
- Duda menor: en 206, la fórmula de CHR para ≥$1000 usa `reg_[slot] & 0x3F` tal cual el encargo; no aplica el enmascaramiento par (& 0x3E) de las ranuras 0-1, lo sigo al pie de la letra.
- No compilado ni probado aquí: relectura hecha, sin avisos previsible con -Wall -Wextra (casts `static_cast` en sumas que pasan de 8 bits).

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

