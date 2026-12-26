codigo=0 cortado=false turnos=12 segundos=392 error=false

Listo. Todos los cambios aplicados con Edit:

**Archivos tocados**
- `src/core/cartridge.cpp`: en NES 2.0, los nibbles de b9 ahora son bits 8-11 del conteo (`(b9 & 15) << 8 | file[4]` y `(b9 >> 4) << 8 | file[5]`), y la forma exponente usa `expBytes(file[4])`/`expBytes(file[5])`. Comentario de `expBytes` actualizado.
- `src/core/mappers.cpp`: MMC1 modo PRG 3 en $C000 → `cart.prg.size() == 524288 ? half + 15 : banks - 1`; CHR de 8 KB ahora multiplica por `4096`.
- `src/core/mmc3.cpp`: fuera `bank &= 0x3F;` en `chrOffset`; umbral del IRQ `>= 10` (también en el comentario); `serialize` incluye `s.io(a12High_); s.io(lowSince_);`.

**Decisiones/dudas**
- No se tocó nada más; los cambios previos ya correctos quedaron igual.
- Nota: con CHR de 8 KB en MMC1, `chr0_ & 0x1E` da banks hasta 15 y ahora la base es 4 KB por bank (como pide el encargo); no hay riesgo de desborde porque `ppuRead` aplica `% size`.
- Nada compilado ni probado aquí: solo relectura del código.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

