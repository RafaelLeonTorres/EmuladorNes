// Ranuras de estado y pregunta de continuar.
#include "ui.h"
#include "../app.h"
#include "../saves.h"
#include <imgui.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <string>

namespace nes::ui {
namespace {

std::array<SDL_Texture*, saves::kSlots> g_thumbs{};  // nullptr = sin miniatura

void loadThumbnails(App& app) {
    releaseThumbnails();
    for (int n = 1; n <= saves::kSlots; ++n) {
        SDL_Surface* s = SDL_LoadPNG((app.statePath(n) + ".png").c_str());
        if (!s) continue;
        g_thumbs[static_cast<std::size_t>(n - 1)] = SDL_CreateTextureFromSurface(app.renderer, s);
        SDL_DestroySurface(s);
    }
}

// Fondo oscurecido y ventana centrada del tamaño de su contenido.
void beginDialog(const char* name) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y), IM_COL32(0, 0, 0, 150));
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::Begin(name, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize);
}

} // namespace

void releaseThumbnails() {
    for (SDL_Texture*& t : g_thumbs) {
        SDL_DestroyTexture(t);
        t = nullptr;
    }
}

void drawSlots(App& app) {
    beginDialog("##ranuras");
    if (ImGui::IsWindowAppearing()) {
        ImGui::SetWindowFocus();
        loadThumbnails(app);
    }

    ImGui::TextUnformatted(app.slotsSaving ? "Guardar estado" : "Cargar estado");
    ImGui::Separator();

    // 5 columnas; en ventanas pequeñas las miniaturas se encogen para que quepan.
    const float scale = ImGui::GetStyle().FontScaleDpi;
    const float fit = (ImGui::GetMainViewport()->Size.x - 64.0f) / 5.0f - ImGui::GetStyle().ItemSpacing.x - 8.0f;
    const float width = std::min(128.0f * scale, fit);
    const ImVec2 thumb(width, width * 240.0f / 256.0f);
    const float line = ImGui::GetTextLineHeight();
    const ImVec2 card(thumb.x + 8.0f, thumb.y + line * 2.0f + 12.0f);

    int chosen = 0;  // ranura pulsada; se actúa fuera del bucle
    for (int n = 1; n <= saves::kSlots; ++n) {
        ImGui::PushID(n);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##carta", false, ImGuiSelectableFlags_None, card)) chosen = n;
        if (n == app.slot) ImGui::SetItemDefaultFocus();

        const std::string date = app.slotDate(n);
        SDL_Texture* texture = g_thumbs[static_cast<std::size_t>(n - 1)];
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 a(p.x + 4.0f, p.y + 4.0f);
        const ImVec2 b(a.x + thumb.x, a.y + thumb.y);
        if (!date.empty() && texture) dl->AddImage(reinterpret_cast<ImTextureID>(texture), a, b);
        else dl->AddRectFilled(a, b, IM_COL32(45, 50, 70, 255));

        // Los textos se dibujan dentro de la carta: como widgets quedarían debajo de ella.
        char label[16];
        std::snprintf(label, sizeof label, "Ranura %d", n);
        const ImU32 color = ImGui::GetColorU32(ImGuiCol_Text);
        dl->PushClipRect(p, ImVec2(p.x + card.x, p.y + card.y), true);
        std::string when = date.empty() ? "Vacía" : date;
        if (!date.empty() && ImGui::CalcTextSize(date.c_str()).x > thumb.x) when.erase(5, 5);  // carta estrecha: sin el año
        dl->AddText(ImVec2(a.x, b.y + 4.0f), color, label);
        dl->AddText(ImVec2(a.x, b.y + 4.0f + line), color, when.c_str());
        dl->PopClipRect();

        ImGui::PopID();
        if (n % 5 != 0) ImGui::SameLine();
    }

    if (!app.slotsSaving && app.canUndoLoad()) {
        if (ImGui::Button("Deshacer última carga")) {
            app.undoLoad();
            app.showScreen(Screen::Playing);
        }
        ImGui::SameLine();
    }
    if (ImGui::Button("Volver")) app.showScreen(Screen::PauseMenu);
    ImGui::TextDisabled("A elegir  ·  B volver  ·  F6/F7 cambian de ranura al jugar");
    ImGui::End();

    if (!chosen) return;
    if (!app.slotsSaving && app.slotDate(chosen).empty()) {
        app.toast("La ranura " + std::to_string(chosen) + " está vacía");
        return;
    }
    app.slot = chosen;
    if (app.slotsSaving) app.saveState();
    else app.loadState();
    app.showScreen(Screen::Playing);
}

void drawResume(App& app) {
    beginDialog("##continuar");
    if (ImGui::IsWindowAppearing()) ImGui::SetWindowFocus();

    ImGui::TextUnformatted(app.gameName().c_str());
    ImGui::Separator();
    ImGui::TextUnformatted("¿Continuar donde lo dejaste?");

    if (ImGui::Button("Continuar")) app.resume(true);
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button("Empezar de nuevo")) app.resume(false);
    ImGui::End();
}

} // namespace nes::ui
