// Pantalla de ajustes.
#include "ui.h"
#include "../app.h"
#include "../files.h"
#include <imgui.h>
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace nes::ui {
namespace {

// Archivos .pal de una carpeta, ordenados por nombre.
std::vector<std::string> paletteFiles(const std::string& folder) {
    std::vector<std::string> names;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(toPath(folder), ec), end; !ec && it != end; it.increment(ec)) {
        std::string ext = toUtf8(it->path().extension());
        for (char& ch : ext) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
        if (ext == ".pal") names.push_back(toUtf8(it->path().filename()));
    }
    std::sort(names.begin(), names.end());
    return names;
}

} // namespace

void drawSettings(App& app) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y), IM_COL32(0, 0, 0, 150));

    const float scale = ImGui::GetStyle().FontScaleDpi;
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(std::min(640.0f * scale, vp->Size.x - 32.0f),
                                    std::min(640.0f * scale, vp->Size.y - 32.0f)), ImGuiCond_Always);

    ImGui::Begin("Ajustes", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    if (ImGui::IsWindowAppearing()) ImGui::SetWindowFocus();

    static std::vector<std::string> palettes;
    if (ImGui::IsWindowAppearing()) palettes = paletteFiles(app.base + "Paletas");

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
            ImGui::Combo("Tamaño", &c.scaleMode, "Ajustar a la ventana\0Múltiplo entero\0Estirar\0");
            ImGui::Combo("Proporción", &c.aspect, "Televisor (8:7)\0""4:3\0Píxel cuadrado\0");
            ImGui::Combo("Recortar bordes", &c.overscan, "No\0Arriba y abajo\0Los cuatro lados\0");
            ImGui::Combo("Filtro", &c.filter, "Píxel exacto\0Nítido suave\0Lineal\0");
            int up = c.upscale - 1;
            if (ImGui::Combo("Escalador", &up, "Ninguno\0Scale2x\0Scale3x\0")) c.upscale = up + 1;
            ImGui::Checkbox("Líneas de televisor", &c.scanlines);
            ImGui::Checkbox("Máscara CRT", &c.crtMask);
            const char* current = c.palette.empty() ? "Integrada" : c.palette.c_str();
            if (ImGui::BeginCombo("Paleta", current)) {
                if (ImGui::Selectable("Integrada", c.palette.empty())) { c.palette.clear(); app.applyVideo(); }
                for (const std::string& name : palettes)
                    if (ImGui::Selectable(name.c_str(), name == c.palette)) { c.palette = name; app.applyVideo(); }
                ImGui::EndCombo();
            }
            bool noLimit = !c.spriteLimit;
            if (ImGui::Checkbox("Quitar el límite de 8 sprites (menos parpadeo)", &noLimit)) {
                c.spriteLimit = !noLimit;
                app.applyVideo();
            }
            ImGui::Checkbox("Mostrar FPS", &c.showFps);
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
        if (ImGui::BeginTabItem("Controles")) { drawControlsTab(app); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Atajos")) { drawHotkeysTab(app); ImGui::EndTabItem(); }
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
