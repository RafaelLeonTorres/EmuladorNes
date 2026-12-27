// Pantalla de trucos Game Genie.
#include "ui.h"
#include "../app.h"
#include <imgui.h>
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace nes::ui {

void drawCheats(App& app) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y), IM_COL32(0, 0, 0, 150));

    const float scale = ImGui::GetStyle().FontScaleDpi;
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(std::min(520.0f * scale, vp->Size.x - 32.0f), std::min(560.0f * scale, vp->Size.y - 32.0f)));

    ImGui::Begin("Trucos", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    static char code[9] = "";
    static char name[40] = "";

    if (ImGui::IsWindowAppearing()) {
        code[0] = 0;
        name[0] = 0;
        ImGui::SetWindowFocus();
    }

    std::vector<CheatEntry> list = app.cheatList;
    bool changed = false;
    std::size_t remove = list.size();

    if (list.empty()) {
        ImGui::TextDisabled("Sin códigos para este juego.");
    } else {
        for (std::size_t i = 0; i < list.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            const std::string label = list[i].code + "  " + list[i].name;
            if (ImGui::Checkbox(label.c_str(), &list[i].enabled)) changed = true;
            ImGui::SameLine();
            if (ImGui::SmallButton("Quitar")) remove = i;
            ImGui::PopID();
        }
    }

    ImGui::SeparatorText("Añadir código Game Genie");
    ImGui::InputText("Código", code, sizeof code, ImGuiInputTextFlags_CharsUppercase);

    // Teclado de letras para el mando: las 16 del alfabeto Game Genie en dos filas.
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

    ImGui::InputText("Nombre (opcional)", name, sizeof name);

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

    if (remove < list.size()) {
        list.erase(list.begin() + static_cast<std::ptrdiff_t>(remove));
        changed = true;
    }
    if (changed) app.setCheats(list);

    ImGui::Separator();
    if (ImGui::Button("Volver")) app.showScreen(Screen::PauseMenu);
    ImGui::End();
}

} // namespace nes::ui
