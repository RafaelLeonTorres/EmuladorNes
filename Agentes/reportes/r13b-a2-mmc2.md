codigo=0 cortado=false turnos=5 segundos=232 error=false

Reporte:

- Creado `src/core/mmc2.cpp` (~75 líneas): clase `Mmc2` en namespace anónimo, única para mapper 9 y 10 vía `mmc4_` fijado en el constructor; `makeMmc2` al final.
- Registros por `addr & 0xF000` como indica el encargo; 0x8000/0x9000 sin efecto.
- PRG: MMC2 con ventana de 8 KB en $8000 y los tres últimos bancos de 8 KB; MMC4 con banco de 16 KB y el último fijo. `prgAt` ya aplica `% count`, así que los índices `last - 3` etc. quedan seguros aunque el PRG sea pequeño.
- Pestillos: latch cambia después de la lectura; condición exacta del encargo (`half == 1 || mmc4_ || (addr & 7) == 0`). `ppuPeek` reenvía a `Mapper::ppuRead` sin tocar el pestillo.
- `serialize` guarda prg, chr y latch (std::array es trivially copyable); `mmc4_` se deduce de la cabecera.
- Sin compilar aquí; no requiere cambios en `mapper.h`. Ninguna duda abierta.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

