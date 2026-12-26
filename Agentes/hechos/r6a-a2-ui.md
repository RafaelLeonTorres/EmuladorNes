<!-- pensar: 0 -->
# Encargo: `src/app/ui/ui.cpp` y `src/app/video.cpp`

Lee SOLO `src/app/ui/ui.h`, `src/app/video.h` y `src/app/config.h`. No abras nada más (NUNCA la carpeta `third_party`). Escribe cada archivo con Write, de una sola vez. SDL 3 y Dear ImGui 1.93. Sin avisos con /W4. Todo en `namespace nes` (ui en `namespace nes::ui`). NO escribas `drawPauseMenu` ni `drawSettings`: son de otro encargo.

## ui.cpp
Incluye `ui.h`, `<imgui.h>`, `<imgui_impl_sdl3.h>`, `<imgui_impl_sdlrenderer3.h>`, `<filesystem>`, `<system_error>`, `<string>`.

- `init(window, renderer)`: IMGUI_CHECKVERSION(); ImGui::CreateContext(); `ImGuiIO& io`; io.IniFilename = nullptr; io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad. `float scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());` (si <= 0, 1.0f). ImGui::StyleColorsDark(); en `ImGuiStyle& style`: WindowRounding 8, FrameRounding 4, GrabRounding 4, FramePadding (10,6), ItemSpacing (8,8), WindowPadding (16,16); después `style.ScaleAllSizes(scale)`, `style.FontSizeBase = 20.0f`, `style.FontScaleDpi = scale`. Fuente: si existe "C:\\Windows\\Fonts\\segoeui.ttf", `io.Fonts->AddFontFromFileTTF(esa ruta);` (sin tamaño). Luego `ImGui_ImplSDL3_InitForSDLRenderer(window, renderer)` (si falla, return false), `ImGui_ImplSDL3_SetGamepadMode(ImGui_ImplSDL3_GamepadMode_AutoAll)`, return `ImGui_ImplSDLRenderer3_Init(renderer)`.
- `shutdown()`: si no hay `ImGui::GetCurrentContext()`, nada; si hay: ImGui_ImplSDLRenderer3_Shutdown(); ImGui_ImplSDL3_Shutdown(); ImGui::DestroyContext().
- `processEvent(e)`: ImGui_ImplSDL3_ProcessEvent(&e).
- `begin()`: ImGui_ImplSDLRenderer3_NewFrame(); ImGui_ImplSDL3_NewFrame(); ImGui::NewFrame().
- `end(renderer)`: ImGui::Render(); SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y); ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer); SDL_SetRenderScale(renderer, 1.0f, 1.0f).
- `capturesBack()`: return ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel) || ImGui::IsAnyItemActive();
- `drawToast(text)`: `const ImGuiViewport* vp = ImGui::GetMainViewport();` SetNextWindowPos((vp->WorkPos.x + 16, vp->WorkPos.y + vp->WorkSize.y - 16), ImGuiCond_Always, (0.0f, 1.0f)); SetNextWindowBgAlpha(0.75f); Begin("##aviso", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs); TextUnformatted(text.c_str()); End().

## video.cpp
Incluye `video.h`.
- `init(renderer)`: renderer_ = renderer; texture_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, kScreenW, kScreenH); return texture_ != nullptr.
- `destroy()`: si texture_, SDL_DestroyTexture y ponlo a nullptr.
- `draw(pixels, config)`: si no hay textura, nada. SDL_UpdateTexture(texture_, nullptr, pixels, kScreenW * 4); SDL_SetTextureScaleMode(texture_, config.smooth ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST); tamaño de salida con SDL_GetCurrentRenderOutputSize(renderer_, &outW, &outH); aspecto = (config.tvAspect ? 256.0 * 8.0 / 7.0 : 256.0) / 240.0; la imagen más grande que quepa con ese aspecto, centrada; SDL_RenderTexture(renderer_, texture_, nullptr, &dst).
