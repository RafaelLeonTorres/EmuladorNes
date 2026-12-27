<!-- pensar: 0 -->
# Encargo: trucos Game Genie. Crear `src/app/cheats.cpp` y `src/app/ui/cheats.cpp`

Lee SOLO `src/app/cheats.h`, `src/core/genie.h`, `src/app/files.h`, `src/app/app.h`, `src/app/ui/ui.h` y `src/app/ui/pause.cpp` (como ejemplo de estilo). No abras nada más. Los `.h` ya están listos: NO los cambies. Crea los dos archivos con Write. Sin avisos con /W4. Comentarios en español.

## Archivo 1: `src/app/cheats.cpp` (cópialo tal cual)
```cpp
// Guardar y leer los trucos de un juego.
#include "cheats.h"
#include "files.h"

#include <filesystem>
#include <sstream>
#include <system_error>

namespace nes::cheats {

std::vector<CheatEntry> load(const std::string& path) {
    const std::vector<u8> bytes = readFile(path, 65536);
    std::istringstream in(std::string(bytes.begin(), bytes.end()));
    std::vector<CheatEntry> list;
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream parts(line);
        std::string flag, code, name;
        if (!(parts >> flag >> code) || (flag != "0" && flag != "1")) continue;
        std::getline(parts >> std::ws, name);
        for (char& c : code)
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        Cheat decoded;
        if (decodeGameGenie(code, decoded)) list.push_back({code, name, flag == "1"});
    }
    return list;
}

bool save(const std::string& path, const std::vector<CheatEntry>& list) {
    if (list.empty()) {
        std::error_code ec;
        std::filesystem::remove(toPath(path), ec);
        return !ec;
    }
    std::string text;
    for (const CheatEntry& e : list)
        text += std::string(e.enabled ? "1 " : "0 ") + e.code + (e.name.empty() ? "" : " " + e.name) + "\n";
    return writeFileSafe(path, std::vector<u8>(text.begin(), text.end()));
}

std::vector<Cheat> active(const std::vector<CheatEntry>& list) {
    std::vector<Cheat> out;
    for (const CheatEntry& e : list) {
        Cheat c;
        if (e.enabled && decodeGameGenie(e.code, c)) out.push_back(c);
    }
    return out;
}

} // namespace nes::cheats
```

## Archivo 2: `src/app/ui/cheats.cpp`
`namespace nes::ui`, con `#include "ui.h"`, `"../app.h"`, `<imgui.h>`, `<cstring>`, `<string>`, `<vector>`. Define `void drawCheats(App& app)`:

1. Fondo oscurecido y ventana centrada como en pause.cpp, pero con título "Trucos", tamaño `std::min(520*scale, vp->Size.x - 32)` por `std::min(560*scale, vp->Size.y - 32)` (incluye `<algorithm>`), flags `NoCollapse | NoResize | NoMove | NoSavedSettings`.
2. `static char code[9] = ""; static char name[40] = "";`
   `if (ImGui::IsWindowAppearing()) { code[0] = 0; name[0] = 0; ImGui::SetWindowFocus(); }`
3. Trabaja sobre una copia: `std::vector<CheatEntry> list = app.cheatList; bool changed = false; std::size_t remove = list.size();`
4. Si la lista está vacía: `ImGui::TextDisabled("Sin códigos para este juego.");`
   Si no, por cada elemento `i` (con `ImGui::PushID(static_cast<int>(i))` y `PopID`):
   - `const std::string label = list[i].code + "  " + list[i].name;`
   - `if (ImGui::Checkbox(label.c_str(), &list[i].enabled)) changed = true;`
   - `ImGui::SameLine(); if (ImGui::SmallButton("Quitar")) remove = i;`
5. `ImGui::SeparatorText("Añadir código Game Genie");`
   `ImGui::InputText("Código", code, sizeof code, ImGuiInputTextFlags_CharsUppercase);`
6. Teclado de letras para el mando, en dos filas de 8:
```cpp
const char* const letters = "APZLGITYEOXUKSVN";
for (int i = 0; i < 16; ++i) {
    if (i % 8 != 0) ImGui::SameLine();
    const char key[2] = {letters[i], 0};
    ImGui::PushID(100 + i);
    if (ImGui::Button(key, ImVec2(36.0f * scale, 0.0f))) {
        const std::size_t len = std::strlen(code);
        if (len < 8) { code[len] = letters[i]; code[len + 1] = 0; }
    }
    ImGui::PopID();
}
if (ImGui::Button("Borrar letra") && code[0] != 0) code[std::strlen(code) - 1] = 0;
```
7. `ImGui::InputText("Nombre (opcional)", name, sizeof name);`
8. Botón Añadir, solo activo si el código vale:
```cpp
Cheat decoded;
const bool valid = decodeGameGenie(code, decoded);
ImGui::BeginDisabled(!valid);
if (ImGui::Button("Añadir")) {
    std::string upper = code;
    for (char& c : upper)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    list.push_back({upper, name, true});
    changed = true;
    remove = list.size();
    code[0] = 0;
    name[0] = 0;
}
ImGui::EndDisabled();
if (!valid && code[0] != 0) ImGui::TextDisabled("Un código tiene 6 u 8 de esas letras.");
```
9. `if (remove < list.size()) { list.erase(list.begin() + static_cast<std::ptrdiff_t>(remove)); changed = true; }`
   `if (changed) app.setCheats(list);`
10. `ImGui::Separator(); if (ImGui::Button("Volver")) app.showScreen(Screen::PauseMenu);` y `ImGui::End();`

Termina con un reporte de menos de 10 líneas.
