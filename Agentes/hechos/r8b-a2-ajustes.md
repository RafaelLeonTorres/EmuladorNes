<!-- pensar: 0 -->
# Encargo: menú de pausa, pregunta de salida y ajustes de la biblioteca

Lee SOLO `src/app/ui/pause.cpp`, `src/app/ui/settings.cpp`, `src/app/ui/ui.h`, `src/app/app.h` y `src/app/config.h`. No abras nada más. NO cambies los `.h`. Escribe primero pause.cpp y después settings.cpp, cada uno completo con un Write. Sin avisos con /W4. Comentarios en español.

## src/app/ui/pause.cpp
`drawPauseMenu` queda igual salvo:
- El botón "Juegos" pasa a llamarse "Biblioteca" (sigue llamando a app.showGames()).
- "Salir" llama a `app.requestExit()` en vez de poner running = false.

Añade `void drawExitConfirm(App& app)` (declarada en ui.h):
```cpp
void drawExitConfirm(App& app) {
    if (!app.askExit) return;
    if (!ImGui::IsPopupOpen("Salir")) ImGui::OpenPopup("Salir");
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("Salir", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextUnformatted("¿Salir del emulador?");
        if (ImGui::Button("Salir")) app.running = false;
        ImGui::SameLine();
        const bool cancel = ImGui::Button("Cancelar");
        ImGui::SetItemDefaultFocus();  // por defecto, la opción que no pierde nada
        if (cancel || ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false)) {
            app.askExit = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
```

## src/app/ui/settings.cpp
Pestaña General, además de lo que ya hay:
```cpp
int start = c.startInLibrary ? 0 : 1;
if (ImGui::Combo("Al abrir", &start, "Biblioteca\0Último juego\0")) c.startInLibrary = start == 0;
ImGui::Checkbox("Confirmar al salir", &c.confirmExit);
```
Pestaña nueva "Carpetas", después de Audio:
- `ImGui::TextWrapped("%s", (app.base + "Roms").c_str());` (siempre se usa).
- Por cada i de `c.romFolders`: PushID(i), botón "Quitar", SameLine, `TextWrapped("%s", ruta)`, PopID. No borres dentro del bucle: guarda el índice (`std::size_t remove = static_cast<std::size_t>(-1);`) y llama a `app.removeFolder(remove)` después.
- Botón "Añadir carpeta..." → app.addFolderDialog().
El resto de settings.cpp no cambia.
