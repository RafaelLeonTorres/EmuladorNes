// Pantalla de ajustes.
#include "ui.h"
#include "../app.h"
#include <imgui.h>
#include <algorithm>
#include <cstddef>

namespace nes::ui {

void drawSettings(App& app) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y), IM_COL32(0, 0, 0, 150));

    const float scale = ImGui::GetStyle().FontScaleDpi;
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(std::min(560.0f * scale, vp->Size.x - 32.0f),
                                    std::min(440.0f * scale, vp->Size.y - 32.0f)), ImGuiCond_Always);

    ImGui::Begin("Ajustes", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    if (ImGui::IsWindowAppearing()) ImGui::SetWindowFocus();

    Config& c = app.config;

    if (ImGui::BeginTabBar("##pestanas")) {
        if (ImGui::BeginTabItem("General")) {
            ImGui::Checkbox("Pausar si la ventana pierde el foco", &c.pauseOnFocusLoss);
            bool full = c.fullscreen;
            if (ImGui::Checkbox("Pantalla completa", &full)) app.toggleFullscreen();
            int start = c.startInLibrary ? 0 : 1;
            if (ImGui::Combo("Al abrir", &start, "Biblioteca\0Último juego\0")) c.startInLibrary = start == 0;
            ImGui::Checkbox("Confirmar al salir", &c.confirmExit);
            ImGui::Checkbox("Guardar al salir y ofrecer continuar", &c.autoSave);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Video")) {
            ImGui::Checkbox("Aspecto de televisor (8:7)", &c.tvAspect);
            ImGui::Checkbox("Suavizado", &c.smooth);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Audio")) {
            int vol = static_cast<int>(c.volume * 100.0f + 0.5f);
            if (ImGui::SliderInt("Volumen", &vol, 0, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp))
                c.volume = static_cast<float>(vol) / 100.0f;
            ImGui::SliderInt("Latencia (ms)", &c.audioLatencyMs, 20, 200, "%d", ImGuiSliderFlags_AlwaysClamp);
            ImGui::TextDisabled("La latencia se aplica al volver a abrir el programa.");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Carpetas")) {
            ImGui::TextWrapped("%s", (app.base + "Roms").c_str());
            std::size_t remove = static_cast<std::size_t>(-1);
            for (std::size_t i = 0; i < c.romFolders.size(); ++i) {
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Button("Quitar")) remove = i;
                ImGui::SameLine();
                ImGui::TextWrapped("%s", c.romFolders[i].c_str());
                ImGui::PopID();
            }
            if (ImGui::Button("Añadir carpeta...")) app.addFolderDialog();
            if (remove != static_cast<std::size_t>(-1)) app.removeFolder(remove);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::Separator();
    if (ImGui::Button("Volver")) app.closeSettings();

    ImGui::End();
}

} // namespace nes::ui
