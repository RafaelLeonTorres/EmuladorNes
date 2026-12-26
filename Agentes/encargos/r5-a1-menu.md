<!-- pensar: 0 -->
# Encargo: correcciones de `src/app/menu.cpp`

Lee solo `src/app/menu.cpp`. Aplica estos cambios con Edit y termina.

1. En Windows `path::string()` usa la página de códigos local y lanza una excepción con algunos nombres. Agrega al namespace anónimo:
```cpp
std::string utf8(const std::filesystem::path& p) {
    const std::u8string u = p.u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}
```
y úsala en `isNes` (`lower(utf8(p.extension()))`), en `e.path = utf8(entry.path())` y en `e.name = utf8(entry.path().stem())`.
2. El texto "Copia archivos .nes..." no cabe en 512 px. Pártelo en dos líneas: "Copia archivos .nes en la carpeta Roms" en y = 84 y "o arrastra uno a esta ventana." en y = 98.
3. `ascii(input.padName(0))` puede pasar del ancho junto con "Mando: ": usa `ascii("Mando: " + std::string(input.padName(0)))`.
