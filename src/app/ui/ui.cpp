// Implementación de la interfaz con Dear ImGui.
#include "ui.h"
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <filesystem>
#include <system_error>
#include <string>

namespace nes {
namespace ui {

bool init(SDL_Window* window, SDL_Renderer* renderer) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigNavCursorVisibleAlways = true;  // si no, A no activa nada hasta mover la cruceta

    float scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (scale <= 0.0f) scale = 1.0f;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.FramePadding = ImVec2(10.0f, 6.0f);
    style.ItemSpacing = ImVec2(8.0f, 8.0f);
    style.WindowPadding = ImVec2(16.0f, 16.0f);
    style.ScaleAllSizes(scale);
    style.FontSizeBase = 20.0f;
    style.FontScaleDpi = scale;

    // Fuente nativa de Windows; si no está, ImGui usa la suya por defecto.
    std::error_code ec;
    if (std::filesystem::exists("C:\\Windows\\Fonts\\segoeui.ttf", ec))
        io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf");

    if (!ImGui_ImplSDL3_InitForSDLRenderer(window, renderer)) return false;
    ImGui_ImplSDL3_SetGamepadMode(ImGui_ImplSDL3_GamepadMode_AutoAll);
    return ImGui_ImplSDLRenderer3_Init(renderer);
}

void shutdown() {
    releaseCovers();
    releaseThumbnails();
    if (!ImGui::GetCurrentContext()) return;
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void processEvent(const SDL_Event& e) {
    ImGui_ImplSDL3_ProcessEvent(&e);
}

void begin() {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void end(SDL_Renderer* renderer) {
    ImGui::Render();
    const ImGuiIO& io = ImGui::GetIO();
    // La interfaz se dibuja a la resolución real del framebuffer, no a la de la textura.
    SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}

void setNavigation(bool on) {
    constexpr ImGuiConfigFlags nav = ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    ImGuiIO& io = ImGui::GetIO();
    if (on) io.ConfigFlags |= nav;
    else io.ConfigFlags &= ~nav;
}

bool capturesBack() {
    return ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)
        || ImGui::IsAnyItemActive();
}

void drawFps(int fps) {
    const std::string text = std::to_string(fps) + " FPS";
    const ImVec2 origin = ImGui::GetMainViewport()->WorkPos;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddText(ImVec2(origin.x + 9.0f, origin.y + 7.0f), IM_COL32(0, 0, 0, 255), text.c_str());  // sombra
    dl->AddText(ImVec2(origin.x + 8.0f, origin.y + 6.0f), IM_COL32(255, 255, 255, 255), text.c_str());
}

void drawToast(const std::string& text, bool top) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const ImVec2 pos = top ? ImVec2(vp->WorkPos.x + vp->WorkSize.x - 16.0f, vp->WorkPos.y + 16.0f)
                           : ImVec2(vp->WorkPos.x + 16.0f, vp->WorkPos.y + vp->WorkSize.y - 16.0f);
    ImGui::SetNextWindowPos(pos, ImGuiCond_Always, top ? ImVec2(1.0f, 0.0f) : ImVec2(0.0f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.75f);
    ImGui::Begin("##aviso", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                 ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs);
    ImGui::TextUnformatted(text.c_str());
    ImGui::End();
}

} // namespace ui
} // namespace nes
