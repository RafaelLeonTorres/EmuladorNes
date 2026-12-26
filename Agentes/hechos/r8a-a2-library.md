<!-- pensar: 0 -->
# Encargo: pantalla de biblioteca en `src/app/ui/library.cpp` (archivo nuevo)

Lee SOLO `src/app/ui/ui.h`, `src/app/app.h`, `src/app/library.h`, `src/app/config.h` y `src/app/ui/pause.cpp` (como ejemplo de estilo). No abras nada más. NO cambies ningún otro archivo. Escribe el archivo completo con un solo Write, en menos de 320 líneas. Dear ImGui 1.93, SDL 3. Sin avisos con /W4. Comentarios en español.

Incluye "ui.h", "../app.h", `<imgui.h>`, `<algorithm>`, `<cctype>`, `<cstdint>`, `<cstdio>`, `<map>`, `<string>`, `<vector>`. Todo en `namespace nes::ui`, los auxiliares en un namespace anónimo.

## Portadas
`std::map<std::string, SDL_Texture*> g_covers;` (nombre → textura; nullptr si no hay).
`SDL_Texture* coverFor(App& app, const std::string& name)`: si está en g_covers, devuélvela. Si no:
```cpp
SDL_Texture* t = nullptr;
if (SDL_Surface* s = SDL_LoadPNG(app.coverPath(name).c_str())) {
    t = SDL_CreateTextureFromSurface(app.renderer, s);
    SDL_DestroySurface(s);
}
g_covers[name] = t;
return t;
```
`releaseCovers()` (pública): SDL_DestroyTexture de las no nulas y `g_covers.clear()`.

## Textos
- `lastPlayedText(std::int64_t t)`: t <= 0 → "nunca"; si no, `SDL_DateTime d{}; SDL_TimeToDateTime(SDL_SECONDS_TO_NS(t), &d, true)` y "dd/mm/aaaa" con std::snprintf.
- `playTimeText(std::int64_t s)`: s < 60 → "menos de 1 min"; si hay horas "H h M min"; si no "M min".
- `matches(name, filtro)`: contiene sin distinguir mayúsculas; filtro vacío → true.

## `void drawLibrary(App& app)`
Estado: `static char search[64] = ""; static bool onlyFavorites = false; static int lastDrawn = -10;`
`const bool appearing = ImGui::GetFrameCount() - lastDrawn > 1; lastDrawn = ImGui::GetFrameCount();`
`const float scale = ImGui::GetStyle().FontScaleDpi;`

Ventana a pantalla completa:
```cpp
const ImGuiViewport* vp = ImGui::GetMainViewport();
ImGui::SetNextWindowPos(vp->WorkPos);
ImGui::SetNextWindowSize(vp->WorkSize);
ImGui::Begin("##biblioteca", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
if (appearing) ImGui::SetWindowFocus();
```

Primera fila (con SameLine): `SetNextItemWidth(200*scale)` + `InputTextWithHint("##buscar", "Buscar...", search, sizeof search)`; `SetNextItemWidth(150*scale)` + `Combo("##orden", &app.config.librarySort, "Nombre\0Última vez\0Más jugado\0")`; `Button(app.config.libraryGrid ? "Lista" : "Cuadrícula")` que invierte libraryGrid; `Checkbox("Favoritos", &onlyFavorites)`.
Segunda fila: `Button("Añadir carpeta")` → app.addFolderDialog(); `Button("Ajustes")` → app.openSettings(); `Button("Salir")` → app.requestExit().

Lista a mostrar: `std::vector<const GameEntry*> view` con los de `app.library.games()` que cumplan `matches` y, si onlyFavorites, sean favoritos. Si librarySort == 1 ordénala con std::stable_sort por lastPlayed descendente; si == 2 por playSeconds descendente.
`const std::string target` = app.selected si está en view; si no, la ruta del primero (o "" si view está vacía). Se usa para dar el foco al aparecer.

NO llames a openRom ni toggleFavorite dentro del bucle (cambian los datos que recorres). Guarda `std::string play, favorite; bool openOptions = false;` y actúa después de `ImGui::End()`.

Zona central:
```cpp
const float footer = ImGui::GetTextLineHeightWithSpacing() * 2.0f + ImGui::GetStyle().ItemSpacing.y * 2.0f;
ImGui::BeginChild("##juegos", ImVec2(0.0f, -footer), ImGuiChildFlags_NavFlattened);
```
Sin juegos: `TextWrapped("No hay juegos. Copia archivos .nes en la carpeta Roms o usa Añadir carpeta.")`. Con juegos pero view vacía: "Nada coincide con el filtro."

Para cada elemento, ANTES del Selectable: `if (appearing && e.path == target) ImGui::SetKeyboardFocusHere();`
DESPUÉS del Selectable (`clicked` es lo que devolvió), lo mismo en las dos vistas (hazlo en una función auxiliar):
```cpp
if (ImGui::IsItemFocused()) {
    app.selected = e.path;
    if (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceLeft, false)) openOptions = true;   // botón X
}
if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) { app.selected = e.path; openOptions = true; }
// Mando, teclado o doble clic juegan; un clic suelto del ratón solo selecciona.
if (clicked && !ImGui::IsMouseReleased(ImGuiMouseButton_Left)) play = e.path;
```

Cuadrícula (app.config.libraryGrid):
```cpp
const ImVec2 cover(150.0f * scale, 150.0f * scale * 240.0f / 256.0f);
const ImVec2 card(cover.x + 8.0f, cover.y + ImGui::GetTextLineHeight() + 12.0f);
const float gap = ImGui::GetStyle().ItemSpacing.x;
const int columns = std::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + gap) / (card.x + gap)));
```
Por cada i: `if (i % columns) ImGui::SameLine(); ImGui::PushID(i);`, `const ImVec2 p = ImGui::GetCursorScreenPos();`, `Selectable("##carta", e.path == app.selected, ImGuiSelectableFlags_AllowDoubleClick, card)`, la lógica común, y dibuja encima con `ImDrawList* dl = ImGui::GetWindowDrawList()`:
- portada en (p.x+4, p.y+4) de tamaño cover: si `coverFor(app, e.name)` devuelve textura, `dl->AddImage((ImTextureID)(intptr_t)tex, ...)`; si no, `dl->AddRectFilled` con IM_COL32(45,50,70,255) y el texto "Sin portada" en gris dentro.
- nombre debajo (p.y + cover.y + 8), recortado con `dl->PushClipRect(ImVec2(p.x+4, p.y), ImVec2(p.x+card.x-4, p.y+card.y), true)` y PopClipRect, color `ImGui::GetColorU32(ImGuiCol_Text)`.
- si favorito: "*" amarillo en la esquina superior derecha de la portada. Si `!e.problem.empty()`: "No compatible" en rojo IM_COL32(255,90,90,255) arriba a la izquierda.

Lista (si no es cuadrícula): `BeginTable("##lista", 4, ImGuiTableFlags_RowBg)` con columnas "Nombre" (WidthStretch), "Mapper" (WidthFixed 80*scale), "Última vez" (120*scale), "Tiempo" (150*scale) y `TableHeadersRow()`. Cada fila: `TableNextRow(); TableSetColumnIndex(0); PushID(i)`; el nombre va como etiqueta del Selectable (con "* " delante si es favorito) con `ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick`, la lógica común, y en las otras columnas: "No compatible" en rojo o el número de mapper; lastPlayedText; playTimeText (o "-" si es 0).

Después: `ImGui::EndChild();`

Atajos (dentro de la ventana, fuera del child):
```cpp
const bool typing = ImGui::GetIO().WantTextInput;
if (!typing && !app.selected.empty() && (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false) || ImGui::IsKeyPressed(ImGuiKey_F, false)))
    favorite = app.selected;   // botón Y o tecla F
if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false))
    app.config.libraryGrid = !app.config.libraryGrid;
```

Pie: `ImGui::Separator();` Primera línea: si app.message no está vacío, en rojo con TextColored; si no, del juego con path == app.selected: "nombre  ·  Mapper N  ·  Última vez: ...  ·  tiempo" (o "nombre  ·  problema" en rojo si no se puede jugar). Segunda línea con TextDisabled: "A Jugar   X Opciones   Y Favorito   LB/RB Lista o cuadrícula   (teclado: Enter jugar, F favorito)".

Menú de opciones (dentro de la ventana, fuera del child): `if (openOptions) ImGui::OpenPopup("##opciones");` y `if (ImGui::BeginPopup("##opciones"))` con `MenuItem("Jugar")` → play = app.selected; `MenuItem(esFavorito ? "Quitar de favoritos" : "Añadir a favoritos")` → favorite = app.selected; `MenuItem("Cancelar")`; `EndPopup()`.

Después de `ImGui::End()`: si favorite no está vacío, `app.toggleFavorite(favorite);`. Si play no está vacío: busca la entrada; si tiene problem, `app.toast(problem)`; si no, `app.openRom(play)`.
