// Menú de pausa.
#include "ui.h"
#include "../app.h"
#include <imgui.h>
#include <cfloat>

namespace nes::ui {

void drawPauseMenu(App& app) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y), IM_COL32(0, 0, 0, 150));

    const float scale = ImGui::GetStyle().FontScaleDpi;
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(340.0f * scale, 0.0f));

    ImGui::Begin("##pausa", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    if (ImGui::IsWindowAppearing()) ImGui::SetWindowFocus();

    ImGui::TextUnformatted(app.gameName().c_str());
    ImGui::Separator();

    const ImVec2 full(-FLT_MIN, 0.0f);

    if (ImGui::Button("Continuar", full)) app.showScreen(Screen::Playing);
    ImGui::SetItemDefaultFocus();

    if (ImGui::Button("Guardar estado", full)) app.openSlots(true);
    if (ImGui::Button("Cargar estado", full)) app.openSlots(false);
    if (ImGui::Button("Reiniciar", full)) {
        app.nes.reset();
        app.toast("Reiniciado");
        app.showScreen(Screen::Playing);
    }
    if (ImGui::Button("Captura", full)) {
        app.screenshot();
        app.showScreen(Screen::Playing);
    }
    if (ImGui::Button("Trucos", full)) app.showScreen(Screen::Cheats);
    if (ImGui::Button("Ajustes", full)) app.openSettings();
    if (ImGui::Button("Biblioteca", full)) app.showGames();
    if (ImGui::Button("Salir", full)) app.requestExit();

    ImGui::End();
}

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

} // namespace nes::ui
