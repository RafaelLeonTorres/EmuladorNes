<!-- pensar: 0 -->
# Encargo: cabecera iNES en `src/core/cartridge.cpp` y nuevo `src/app/library.cpp`

Lee SOLO `src/core/mapper.h`, `src/core/cartridge.cpp`, `src/app/library.h` y `src/app/files.h`. No abras nada más. Escribe cada archivo con Write, de una sola vez: PRIMERO cartridge.cpp. Sin avisos con /W4. Comentarios en español.

## src/core/cartridge.cpp (núcleo: solo biblioteca estándar)
Saca de `loadCartridge` la lectura de la cabecera a `parseRomHeader(data, size, out, error)` (ya está declarada en mapper.h):
- error.clear(); false + "Cabecera NES no válida" si size < 16 o la firma no es 'N','E','S',0x1A.
- Rellena mapper, submapper, battery, trainer, mirroring, prgBytes y chrBytes exactamente como ahora (mismo trato del iNES antiguo con basura y de NES 2.0, incluida expBytes). Valida igual que ahora PRG = 0, PRG no múltiplo de 16 KB y tamaños absurdos, con los mismos mensajes.
`loadCartridge` llama a parseRomHeader y sigue igual: comprueba el largo del archivo, copia PRG/CHR/trainer y crea el mapper. Su comportamiento no cambia.
`mapperSupported(m)`: crea un CartData mínimo (mapper = m, prg de 32 KB, chr y prgRam de 8 KB, todo a cero) y devuelve `makeBasicMapper(d) != nullptr || m == 4`.
El resto del archivo (métodos de Mapper) no cambia.

## src/app/library.cpp (sin SDL; usa las funciones de files.h para rutas y archivos)
Incluye `library.h`, `files.h`, `../core/mapper.h`, `<algorithm>`, `<cctype>`, `<charconv>`, `<filesystem>`, `<fstream>`, `<system_error>`. En `namespace nes`.
- `scan(folders)`: games_.clear(). Por cada carpeta: `const std::filesystem::path dir = toPath(f);` si no es directorio, sigue. Recorre con `recursive_directory_iterator(dir, directory_options::skip_permission_denied, ec)` avanzando con `it.increment(ec)` (sin excepciones). Solo archivos normales con extensión .nes (sin distinguir mayúsculas). path = toUtf8(entry.path()), name = toUtf8(entry.path().stem()). No repitas rutas. Lee solo 16 bytes con std::ifstream (binario); el tamaño del archivo con std::filesystem::file_size(p, ec). Con parseRomHeader: si falla, mapper = -1 y problem = error. Si va bien: mapper; sizeKb = (prgBytes + chrBytes) / 1024; si !mapperSupported(mapper), problem = "Mapper " + std::to_string(mapper) + " no compatible todavía"; si no, y el archivo mide menos de 16 + (trainer ? 512 : 0) + prgBytes + chrBytes, problem = "Archivo incompleto". Llama apply(game). Al final ordena por nombre en minúsculas (por ruta si empatan).
- `apply(game)`: si data_ tiene game.path, copia favorite, lastPlayed y playSeconds.
- `loadData(file)`: data_.clear(); lee línea por línea con std::getline (quita '\r'; ignora vacías y las que empiezan por '#'). Formato con tabuladores: favorito(0/1), lastPlayed, playSeconds, ruta. Lee los números con std::from_chars e ignora las líneas mal formadas. Actualiza las entradas de games_ con apply.
- `saveData(file)`: una primera línea "# biblioteca" y después una por entrada de data_ con ese formato; guarda con writeFileSafe.
- `toggleFavorite(path)`: invierte data_[path].favorite y aplica a la entrada de games_ con esa ruta.
- `recordPlay(path, now, seconds)`: data_[path].lastPlayed = now; data_[path].playSeconds += seconds; aplica a la entrada de games_.
