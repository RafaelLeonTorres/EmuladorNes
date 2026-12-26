<!-- pensar: 0 -->
# Encargo: un fallo en `src/app/config.cpp`

Lee solo `src/app/config.cpp`. `save` escribe comentarios (`; Video`, `; Audio`, `; Juego`, `; Mando`, `; Teclado`) pero no los encabezados que `load` necesita, así que al volver a abrir se pierde todo. Con Edit, después de cada uno de esos cinco comentarios agrega su línea de sección: `[video]`, `[audio]`, `[juego]`, `[mando]`, `[teclado]`. Nada más.
