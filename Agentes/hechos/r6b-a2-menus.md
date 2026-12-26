<!-- pensar: 0 -->
# Encargo: `src/app/ui/pause.cpp` y `src/app/ui/settings.cpp`

Lee SOLO `src/app/ui/ui.h`, `src/app/app.h` y `src/app/config.h`. No abras nada más (NUNCA la carpeta `third_party`). Escribe cada archivo con Write, de una sola vez. Dear ImGui 1.93. Sin avisos con /W4. Ambos incluyen `ui.h`, `../app.h`, `<imgui.h>`; todo en `namespace nes::ui`. La interfaz se maneja con mando, teclado y ratón.

Fondo oscurecido (igual en los dos): `const ImGuiViewport* vp = ImGui::GetMainViewport(); ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y), IM_COL32(0, 0, 0, 150));`
Escala de la interfaz: `const float scale = ImGui::GetStyle().FontScaleDpi;`
Ventana centrada: `ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));`
Justo después de Begin: `if (ImGui::IsWindowAppearing()) ImGui::SetWindowFocus();`

## pause.cpp: `drawPauseMenu(App& app)`
Ventana "##pausa", tamaño `ImVec2(340.0f * scale, 0.0f)`, flags NoDecoration | NoMove | NoSavedSettings. Título `ImGui::TextUnformatted(app.gameName().c_str())` y `ImGui::Separator()`. Botones de ancho completo (`const ImVec2 full(-FLT_MIN, 0.0f);`, incluye `<cfloat>`), en este orden:
- "Continuar": app.showScreen(Screen::Playing). Justo después de este botón: `ImGui::SetItemDefaultFocus();`
- "Guardar estado": app.saveState(); app.showScreen(Screen::Playing)
- "Cargar estado": app.loadState(); app.showScreen(Screen::Playing)
- "Reiniciar": app.nes.reset(); app.toast("Reiniciado"); app.showScreen(Screen::Playing)
- "Ajustes": app.openSettings()
- "Juegos": app.showGames()
- "Salir": app.running = false

## settings.cpp: `drawSettings(App& app)`
Ventana "Ajustes", tamaño (min(560*scale, vp->Size.x - 32), min(440*scale, vp->Size.y - 32)) con ImGuiCond_Always (`<algorithm>`), flags NoCollapse | NoResize | NoMove | NoSavedSettings. `Config& c = app.config;` Pestañas con BeginTabBar("##pestanas") / BeginTabItem:
- "General": Checkbox("Pausar si la ventana pierde el foco", &c.pauseOnFocusLoss); `bool full = c.fullscreen; if (ImGui::Checkbox("Pantalla completa", &full)) app.toggleFullscreen();`
- "Video": Checkbox("Aspecto de televisor (8:7)", &c.tvAspect); Checkbox("Suavizado", &c.smooth)
- "Audio": `int vol = static_cast<int>(c.volume * 100.0f + 0.5f); if (ImGui::SliderInt("Volumen", &vol, 0, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp)) c.volume = static_cast<float>(vol) / 100.0f;` ; SliderInt("Latencia (ms)", &c.audioLatencyMs, 20, 200, "%d", ImGuiSliderFlags_AlwaysClamp); TextDisabled("La latencia se aplica al volver a abrir el programa.")
Después de las pestañas: Separator() y Button("Volver") -> app.closeSettings(). End().
