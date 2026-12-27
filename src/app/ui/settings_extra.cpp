// Pestañas Audio y Emulación de los ajustes.
#include "ui.h"
#include "../app.h"
#include <imgui.h>
#include <initializer_list>
#include <cstddef>
#include <string>
#include <vector>

namespace nes::ui {
namespace {

// Desplegable sobre valores fijos; en items van separados por \0, en el mismo orden.
bool pick(const char* label, int& value, std::initializer_list<int> values, const char* items) {
    int index = 0, i = 0;
    for (const int v : values) {
        if (v == value) index = i;
        ++i;
    }
    if (!ImGui::Combo(label, &index, items)) return false;
    value = values.begin()[index];
    return true;
}

} // namespace

void drawAudioTab(App& app) {
    Config& c = app.config;

    int vol = static_cast<int>(c.volume * 100.0f + 0.5f);
    if (ImGui::SliderInt("Volumen", &vol, 0, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp))
        c.volume = static_cast<float>(vol) / 100.0f;
    ImGui::Checkbox("Silenciar", &c.mute);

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

    ImGui::SliderInt("Latencia (ms)", &c.audioLatencyMs, 20, 200, "%d", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::IsItemDeactivatedAfterEdit()) app.reopenAudio();

    ImGui::SeparatorText("Volumen por canal");
    static const char* kChannels[5] = {"Pulso 1", "Pulso 2", "Triángulo", "Ruido", "Muestras (DMC)"};
    for (int i = 0; i < 5; ++i) {
        if (ImGui::SliderInt(kChannels[i], &c.channelVolume[static_cast<std::size_t>(i)], 0, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp))
            app.applyAudio();
    }
}

void drawEmulationTab(App& app) {
    Config& c = app.config;
    pick("Avance rápido", c.fastSpeed, {2, 3, 4, 6, 8}, "2x\0" "3x\0" "4x\0" "6x\0" "8x\0");
    pick("Cámara lenta", c.slowPercent, {25, 50, 75}, "25 %\0" "50 %\0" "75 %\0");
    if (pick("Rebobinado", c.rewindSeconds, {0, 15, 30, 60, 120},
             "Desactivado\0" "15 segundos\0" "30 segundos\0" "60 segundos\0" "2 minutos\0"))
        app.applyRewind();
    pick("Adelanto de cuadros", c.runAhead, {0, 1, 2}, "No\0" "1 cuadro\0" "2 cuadros\0");
    ImGui::TextWrapped("%s", "El adelanto quita retardo del mando a cambio de más procesador. Las teclas de rebobinado, cámara lenta y cuadro a cuadro se cambian en Atajos.");
}

} // namespace nes::ui
