<!-- pensar: 0 -->
# Encargo: opciones de video en `src/app/config.cpp` y pestaña Video en `src/app/ui/settings.cpp`

Lee SOLO `src/app/config.h`, `src/app/config.cpp`, `src/app/ui/settings.cpp`, `src/app/app.h` y `src/app/files.h`. No abras nada más. Los `.h` ya están actualizados: NO los cambies. Modifica solo los dos `.cpp` con Edit. Sin avisos con /W4. Comentarios en español.

Config ya no tiene `tvAspect` ni `smooth`; tiene `scaleMode`, `aspect`, `overscan`, `filter`, `upscale`, `scanlines`, `crtMask`, `palette`, `spriteLimit`, `showFps` (mira config.h).

## config.cpp
Mismo estilo que ahora.
- En `load`, sección "video" (compara valores en minúsculas con `lower(value)`; un valor desconocido se ignora):
  - `ajuste`: "ajustar" → scaleMode 0; "entero" → 1; "estirar" → 2.
  - `aspecto`: "tv" → aspect 0; "4:3" → 1; "cuadrado" → 2.
  - `recorte`: "no" → overscan 0; "vertical" → 1; "todo" → 2.
  - `filtro`: "exacto" → filter 0; "nitido" → 1; "lineal" → 2.
  - `escalador`: "no" → upscale 1; "scale2x" → 2; "scale3x" → 3.
  - `lineas_tv` → scanlines; `mascara_crt` → crtMask; `limite_sprites` → spriteLimit; `mostrar_fps` → showFps (con parseBool).
  - `paleta`: `palette = value;`
  - Claves antiguas, que hay que seguir leyendo: `aspecto_tv` (parseBool: true → aspect 0, false → aspect 2) y `suavizado` (true → filter 2, false → filter 0).
- En `save`, sección [video]: ya no escribas `aspecto_tv` ni `suavizado`; escribe `ajuste`, `aspecto`, `recorte`, `filtro`, `escalador`, `lineas_tv`, `mascara_crt`, `paleta`, `limite_sprites` y `mostrar_fps` con esos mismos valores de texto.

## settings.cpp
- El alto de la ventana pasa de `440.0f * scale` a `560.0f * scale`.
- Sustituye el contenido de la pestaña "Video" por:
  - `ImGui::Combo("Tamaño", &c.scaleMode, "Ajustar a la ventana\0Múltiplo entero\0Estirar\0");`
  - `ImGui::Combo("Proporción", &c.aspect, "Televisor (8:7)\0""4:3\0Píxel cuadrado\0");` (las comillas partidas evitan que `\0` y `4` se junten)
  - `ImGui::Combo("Recortar bordes", &c.overscan, "No\0Arriba y abajo\0Los cuatro lados\0");`
  - `ImGui::Combo("Filtro", &c.filter, "Píxel exacto\0Nítido suave\0Lineal\0");`
  - Escalador con índice: `int up = c.upscale - 1; if (ImGui::Combo("Escalador", &up, "Ninguno\0Scale2x\0Scale3x\0")) c.upscale = up + 1;`
  - `ImGui::Checkbox("Líneas de televisor", &c.scanlines);` y `ImGui::Checkbox("Máscara CRT", &c.crtMask);`
  - Paleta (ver abajo).
  - `bool noLimit = !c.spriteLimit; if (ImGui::Checkbox("Quitar el límite de 8 sprites (menos parpadeo)", &noLimit)) { c.spriteLimit = !noLimit; app.applyVideo(); }`
  - `ImGui::Checkbox("Mostrar FPS", &c.showFps);`

### Paleta
En el namespace anónimo, una función que devuelve los archivos `.pal` de una carpeta, ordenados:
```cpp
std::vector<std::string> paletteFiles(const std::string& folder) {
    std::vector<std::string> names;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(toPath(folder), ec), end; !ec && it != end; it.increment(ec)) {
        std::string ext = toUtf8(it->path().extension());
        for (char& ch : ext) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
        if (ext == ".pal") names.push_back(toUtf8(it->path().filename()));
    }
    std::sort(names.begin(), names.end());
    return names;
}
```
Dentro de drawSettings, una variable `static std::vector<std::string> palettes;` que se rellena con `if (ImGui::IsWindowAppearing()) palettes = paletteFiles(app.base + "Paletas");` (justo después del `SetWindowFocus`). En la pestaña:
```cpp
const char* current = c.palette.empty() ? "Integrada" : c.palette.c_str();
if (ImGui::BeginCombo("Paleta", current)) {
    if (ImGui::Selectable("Integrada", c.palette.empty())) { c.palette.clear(); app.applyVideo(); }
    for (const std::string& name : palettes)
        if (ImGui::Selectable(name.c_str(), name == c.palette)) { c.palette = name; app.applyVideo(); }
    ImGui::EndCombo();
}
```
Incluye `"../files.h"`, `<filesystem>`, `<string>`, `<system_error>`, `<vector>`.
