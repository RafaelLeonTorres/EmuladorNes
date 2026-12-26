<!-- pensar: 0 -->
# Encargo: pestañas Controles y Atajos en `src/app/ui/controls.cpp` (nuevo) y `src/app/ui/settings.cpp`

Lee SOLO `src/app/config.h`, `src/app/input.h`, `src/app/app.h`, `src/app/ui/ui.h` y `src/app/ui/settings.cpp`. No abras nada más. Los `.h` ya están actualizados: NO los cambies. Crea `controls.cpp` con Write y modifica `settings.cpp` con Edit. Sin avisos con /W4. Comentarios en español. Menos de 350 líneas.

## settings.cpp
1. Después de la pestaña "Audio":
```cpp
if (ImGui::BeginTabItem("Controles")) { drawControlsTab(app); ImGui::EndTabItem(); }
if (ImGui::BeginTabItem("Atajos")) { drawHotkeysTab(app); ImGui::EndTabItem(); }
```
2. El ancho de la ventana pasa de `560.0f * scale` a `640.0f * scale` (solo el ancho; el alto se queda).

## controls.cpp
`namespace nes::ui`, con `#include "ui.h"`, `"../app.h"`, `<imgui.h>`, `<string>`. Declara en `ui.h` ya están `drawControlsTab` y `drawHotkeysTab`.

En un namespace anónimo:
```cpp
// Lo que se está reasignando: tabla (0 botones, 1 atajos), fila y columna.
struct Pending { int table = -1, row = 0, column = 0; };
Pending pending;

const char* const kButtonRows[IdxCount] = {"A", "B", "Select", "Start", "Arriba", "Abajo", "Izquierda", "Derecha", "Turbo A", "Turbo B"};
const char* const kHotRows[HotCount] = {"Menú de pausa", "Guardar estado", "Cargar estado", "Ranura anterior", "Ranura siguiente",
    "Pausa", "Reiniciar", "Avance rápido", "Captura", "Pantalla completa"};
```
- `std::string keyText(SDL_Scancode sc)`: `SDL_GetScancodeName(sc)`; "—" si es SDL_SCANCODE_UNKNOWN o el nombre está vacío.
- `std::string buttonText(SDL_GamepadButton b)`: SOUTH "A", EAST "B", WEST "X", NORTH "Y", BACK "Vista", GUIDE "Guía", START "Menú", LEFT_STICK "L3", RIGHT_STICK "R3", LEFT_SHOULDER "LB", RIGHT_SHOULDER "RB", DPAD_UP "Cruceta arriba", DPAD_DOWN "Cruceta abajo", DPAD_LEFT "Cruceta izq.", DPAD_RIGHT "Cruceta der." (las constantes son SDL_GAMEPAD_BUTTON_SOUTH, etc.). INVALID "—". Cualquier otro: `SDL_GetGamepadStringForButton(b)` o "—" si es nullptr.
- `std::string comboText(u32 combo)`: "—" si es 0; "LT" si tiene kPadLT, "RT" si tiene kPadRT, luego `buttonText` de cada botón 0..SDL_GAMEPAD_BUTTON_COUNT-1 con `padBit`; unidos con " + ".
- Una celda:
```cpp
// Muestra el control actual; al pulsarla se empieza a capturar.
void cell(App& app, int table, int row, int column, Capture kind, const std::string& text) {
    ImGui::TableSetColumnIndex(column);
    const bool waiting = pending.table == table && pending.row == row && pending.column == column;
    const std::string shown = waiting ? "Pulsa... (" + std::to_string(app.input.captureSecondsLeft()) + ")" : text;
    const std::string label = shown + "###" + std::to_string(table) + "-" + std::to_string(row) + "-" + std::to_string(column);
    if (ImGui::Selectable(label.c_str(), waiting) && app.input.capturing() == Capture::None) {
        app.input.beginCapture(kind);
        pending = {table, row, column};
    }
}
```
- `void applyCapture(App& app)`: `Captured got; if (!app.input.takeCaptured(got)) { if (app.input.capturing() == Capture::None) pending.table = -1; return; }`. Si `!got.cancelled && pending.table >= 0`, escribe en `app.config` según tabla y columna (índice de fila con `static_cast<std::size_t>`):
  tabla 0: columna 1 → `keys[row] = got.key`; 2 → `pad[row] = got.button`; 3 → `keys2[row] = got.key`.
  tabla 1: columna 1 → `hotKeys[row] = got.key`; 2 → `hotPad[row] = got.combo`.
  Al final `pending.table = -1`.

### drawControlsTab(App& app)
```cpp
applyCapture(app);
Config& c = app.config;
// Con desplazamiento propio, dejando sitio para el botón Volver.
ImGui::BeginChild("##controles", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + 2 * ImGui::GetStyle().ItemSpacing.y)), ImGuiChildFlags_NavFlattened);
```
Dentro:
1. `const int count = app.input.padCount(); const int first = c.swapPads ? 1 : 0;` y dos `ImGui::TextWrapped`: "Jugador 1: teclado" más (si `first < count`) " y " + `app.input.padName(first)`; "Jugador 2: teclado del jugador 2" más (si `1 - first < count`) " y " + `app.input.padName(1 - first)`. Usa `ImGui::TextWrapped("%s", texto.c_str())`.
2. `ImGui::Checkbox("Intercambiar mandos", &c.swapPads);`
3. `int dz = static_cast<int>(c.stickDeadzone * 100.0f + 0.5f); if (ImGui::SliderInt("Zona muerta", &dz, 10, 90, "%d%%", ImGuiSliderFlags_AlwaysClamp)) c.stickDeadzone = static_cast<float>(dz) / 100.0f;`
4. Turbo. OJO con las comillas partidas (sin ellas `\015` sería un escape octal):
```cpp
const int rates[4] = {10, 15, 20, 30};
int rate = c.turboHz == 10 ? 0 : c.turboHz == 20 ? 2 : c.turboHz == 30 ? 3 : 1;
if (ImGui::Combo("Turbo", &rate, "10 por segundo\0" "15 por segundo\0" "20 por segundo\0" "30 por segundo\0")) c.turboHz = rates[rate];
```
5. `ImGui::Checkbox("Permitir arriba+abajo e izquierda+derecha", &c.allowOpposite);`
6. Tabla:
```cpp
if (ImGui::BeginTable("##botones", 4, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn("Botón"); ImGui::TableSetupColumn("Teclado J1");
    ImGui::TableSetupColumn("Mando"); ImGui::TableSetupColumn("Teclado J2");
    ImGui::TableHeadersRow();
    for (int i = 0; i < IdxCount; ++i) {
        const auto n = static_cast<std::size_t>(i);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(kButtonRows[i]);
        cell(app, 0, i, 1, Capture::Key, keyText(c.keys[n]));
        cell(app, 0, i, 2, Capture::Button, buttonText(c.pad[n]));
        cell(app, 0, i, 3, Capture::Key, keyText(c.keys2[n]));
    }
    ImGui::EndTable();
}
```
7. Botón "Restablecer controles": `const Config def;` y copia `keys`, `keys2`, `pad`, `stickDeadzone`, `turboHz`, `swapPads`, `allowOpposite` de `def` a `c`.
8. `ImGui::TextDisabled("Esc cancela, Supr quita la asignación.");` y `ImGui::EndChild();`

### drawHotkeysTab(App& app)
Igual de forma: `applyCapture(app)`, `BeginChild("##atajos", ...)` con el mismo tamaño, `ImGui::TextUnformatted("Esc siempre abre el menú.");`, tabla "##atajos_tabla" de 3 columnas "Acción", "Teclado", "Mando" con `HotCount` filas (`kHotRows`): `cell(app, 1, i, 1, Capture::Key, keyText(c.hotKeys[n]))` y `cell(app, 1, i, 2, Capture::Combo, comboText(c.hotPad[n]))`. Botón "Restablecer atajos" (copia `hotKeys` y `hotPad` de `const Config def;`), `TextDisabled` igual y `EndChild()`.
