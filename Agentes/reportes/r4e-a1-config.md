codigo=0 cortado=false turnos=7 segundos=124 error=false

Hecho.

**Reporte**
- Archivo cambiado: `src/app/config.cpp` (solo `save`).
- Después de cada comentario (`; Video`, `; Audio`, `; Juego`, `; Mando`, `; Teclado`) se agrega su encabezado `[video]`, `[audio]`, `[juego]`, `[mando]`, `[teclado]` en la línea siguiente, que es lo que `load` busca para activar la sección.
- Los nombres en minúsculas coinciden exactamente con las comparaciones de `section` en `load`. Nada más se modificó.
- No compilado ni probado aquí; queda para el coordinador.

## stderr
[claude-code:unrecognized_model] {"model":"qwen3.8-flash-next-iq3_xxs","query_source":"sdk"}

