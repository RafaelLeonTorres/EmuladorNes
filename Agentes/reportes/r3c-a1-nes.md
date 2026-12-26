codigo=0 cortado=false turnos=32 segundos=1124 error=false

Archivo creado: `src/core/nes.cpp` (~220 líneas). El código del encargo para `read`/`runDma` está copiado tal cual.

Decisiones:
- CRC32 con tabla generada en la función local (polinomio 0xEDB88320, reflejado), como pide el encargo.
- `busRead`/$4016-$4017 y `busWrite` siguen el orden del encargo; $4017 va al APU, no a los mandos.
- `loadState`: tras un `serialize` fallido o con datos sobrantes, restaura leyendo el backup con los tres campos + `serialize`, como indica el encargo. No hace falta guardar magic/version/crc en variables aparte porque `saveState` siempre escribe esos mismos valores.
- Orden en `powerOn`: mapper->reset() antes de cpu.powerOn() (sus lecturas de reset pasan por el bus ya inicializado).

Dudas: ninguna sobre las interfaces; todas coinciden con los `.h`. No compilado ni probado aquí — lo valida el coordinador.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

