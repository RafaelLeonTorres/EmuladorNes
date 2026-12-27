<!-- pensar: 0 -->
# Encargo: pestañas Audio y Emulación en `src/app/ui/settings_extra.cpp` (nuevo)

Lee SOLO `src/app/config.h`, `src/app/app.h`, `src/app/audio.h` y `src/app/ui/ui.h`. No abras nada más. Los `.h` ya están listos: NO los cambies y no toques `settings.cpp`. Crea el archivo con Write. Sin avisos con /W4. Comentarios en español.

`namespace nes::ui`, con `#include "ui.h"`, `"../app.h"`, `<imgui.h>`, `<string>`, `<vector>`.

## `void drawAudioTab(App& app)`
`Config& c = app.config;` y en este orden:
1. Volumen general (cópialo):
```cpp
int vol = static_cast<int>(c.volume * 100.0f + 0.5f);
if (ImGui::SliderInt("Volumen", &vol, 0, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp))
    c.volume = static_cast<float>(vol) / 100.0f;
ImGui::Checkbox("Silenciar", &c.mute);
```
2. Dispositivo de salida:
```cpp
const char* current = c.audioDevice.empty() ? "Predeterminado" : c.audioDevice.c_str();
if (ImGui::BeginCombo("Salida", current)) {
    std::string chosen = c.audioDevice;
    if (ImGui::Selectable("Predeterminado", c.audioDevice.empty())) chosen.clear();
    for (const std::string& device : AudioOut::devices())
        if (ImGui::Selectable(device.c_str(), device == c.audioDevice)) chosen = device;
    ImGui::EndCombo();
    if (chosen != c.audioDevice) {
        c.audioDevice = chosen;
        app.reopenAudio();
    }
}
```
3. `ImGui::SliderInt("Latencia (ms)", &c.audioLatencyMs, 20, 200, "%d", ImGuiSliderFlags_AlwaysClamp);` y si `ImGui::IsItemDeactivatedAfterEdit()` llama a `app.reopenAudio()`.
4. `ImGui::SeparatorText("Volumen por canal");` y cinco deslizadores sobre `c.channelVolume[i]` (índice `static_cast<std::size_t>(i)`), nombres "Pulso 1", "Pulso 2", "Triángulo", "Ruido", "Muestras (DMC)", rango 0-100, formato "%d%%", `ImGuiSliderFlags_AlwaysClamp`. Si un deslizador cambia: `app.applyAudio();`

## `void drawEmulationTab(App& app)`
Cuatro `ImGui::Combo` sobre valores fijos. Para cada uno: busca el índice del valor actual en su tabla, dibuja el combo y, si cambia, guarda `tabla[indice]`. OJO: las cadenas van partidas como aquí, para que `\0` seguido de un número no sea un escape octal.

| Etiqueta | campo de `c` | tabla | elementos del combo |
|---|---|---|---|
| "Avance rápido" | `fastSpeed` | {2, 3, 4, 6, 8} | `"2x\0" "3x\0" "4x\0" "6x\0" "8x\0"` |
| "Cámara lenta" | `slowPercent` | {25, 50, 75} | `"25 %\0" "50 %\0" "75 %\0"` |
| "Rebobinado" | `rewindSeconds` | {0, 15, 30, 60, 120} | `"Desactivado\0" "15 segundos\0" "30 segundos\0" "60 segundos\0" "2 minutos\0"` |
| "Adelanto de cuadros" | `runAhead` | {0, 1, 2} | `"No\0" "1 cuadro\0" "2 cuadros\0"` |

Si cambia "Rebobinado", llama además a `app.applyRewind()`.
Debajo: `ImGui::TextWrapped("%s", "El adelanto quita retardo del mando a cambio de más procesador. Las teclas de rebobinado, cámara lenta y cuadro a cuadro se cambian en Atajos.");`

Termina con un reporte de menos de 10 líneas.
