<!-- pensar: 0 -->
# Encargo: crear `src/app/ui/slots.cpp` (ranuras de estado y pregunta de continuar)

Lee SOLO `src/app/app.h`, `src/app/saves.h`, `src/app/ui/ui.h` y `src/app/ui/pause.cpp` (copia su estilo de ventana centrada). No abras nada más. NO cambies ningún archivo existente: solo crea `src/app/ui/slots.cpp` con UN Write. Sin avisos con /W4. Comentarios en español. Menos de 200 líneas.

Define en `namespace nes::ui` las tres funciones declaradas en ui.h: `drawSlots`, `drawResume` y `releaseThumbnails`. Usa Dear ImGui y SDL3 (`SDL_LoadPNG`, `SDL_CreateTextureFromSurface`, `SDL_DestroyTexture`, `app.renderer`). Incluye `"ui.h"`, `"../app.h"`, `"../saves.h"`, `<imgui.h>`, `<array>`, `<cfloat>`, `<string>`.

## Miniaturas
`std::array<SDL_Texture*, saves::kSlots> g_thumbs{};` (nullptr = sin miniatura). `releaseThumbnails()` destruye las que haya y las pone a nullptr. Para cargar: `releaseThumbnails();` y por cada ranura n (1..saves::kSlots) `SDL_Surface* s = SDL_LoadPNG((app.statePath(n) + ".png").c_str());`; si `s`, crea la textura y `SDL_DestroySurface(s);`.

## drawSlots(app)
- Fondo oscurecido y ventana centrada como el menú de pausa, con `ImGuiWindowFlags_AlwaysAutoResize` además de sus flags (sin SetNextWindowSize). Nombre `"##ranuras"`.
- `if (ImGui::IsWindowAppearing()) { ImGui::SetWindowFocus(); <cargar miniaturas> }`
- Título: `app.slotsSaving ? "Guardar estado" : "Cargar estado"`, seguido de `ImGui::Separator()`.
- Cuadrícula de 5 columnas y 2 filas (usa `ImGui::SameLine()` salvo tras la 5.ª). Con `const float scale = ImGui::GetStyle().FontScaleDpi;`, miniatura de `ImVec2 thumb(128.0f * scale, 120.0f * scale)` y carta `ImVec2 card(thumb.x + 8.0f, thumb.y + ImGui::GetTextLineHeight() * 2.0f + 12.0f)`.
- Cada carta: `ImGui::PushID(n);`, `const ImVec2 p = ImGui::GetCursorScreenPos();`, `const bool clicked = ImGui::Selectable("##carta", false, ImGuiSelectableFlags_None, card);`, justo después `if (n == app.slot) ImGui::SetItemDefaultFocus();`, y se dibuja con `ImDrawList* dl = ImGui::GetWindowDrawList();`:
  - `const std::string date = app.slotDate(n);`
  - Imagen en `ImVec2 a(p.x + 4.0f, p.y + 4.0f)` hasta `a + thumb`: si `!date.empty()` y hay textura, `dl->AddImage(reinterpret_cast<ImTextureID>(g_thumbs[n - 1]), a, b);`; si no, `dl->AddRectFilled(a, b, IM_COL32(45, 50, 70, 255));`
  - Debajo, "Ranura N" y en la línea siguiente `date` o "Vacía" con `ImGui::GetColorU32(ImGuiCol_Text)`.
  - `ImGui::PopID();`
- Al pulsar la carta n (guarda la n elegida y actúa DESPUÉS del bucle):
  - Guardando: `app.slot = n; app.saveState(); app.showScreen(Screen::Playing);`
  - Cargando: si la ranura está vacía, `app.toast("La ranura " + std::to_string(n) + " está vacía");` y se queda en la pantalla; si no, `app.slot = n; app.loadState(); app.showScreen(Screen::Playing);`
- Debajo de la cuadrícula: si `!app.slotsSaving && app.canUndoLoad()`, botón "Deshacer última carga" (`app.undoLoad(); app.showScreen(Screen::Playing);`) y `ImGui::SameLine();`. Botón "Volver": `app.showScreen(Screen::PauseMenu);`
- Última línea, en gris (`ImGui::TextDisabled`): "A elegir  ·  B volver  ·  F6/F7 cambian de ranura al jugar".

## drawResume(app)
Fondo oscurecido y ventana centrada `"##continuar"` con los mismos flags que la de ranuras; `if (ImGui::IsWindowAppearing()) ImGui::SetWindowFocus();`. Contenido: `app.gameName()`, Separator, "¿Continuar donde lo dejaste?", botón "Continuar" (`app.resume(true);`) seguido de `ImGui::SetItemDefaultFocus();`, `ImGui::SameLine();`, botón "Empezar de nuevo" (`app.resume(false);`).
