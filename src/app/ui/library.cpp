// Pantalla de biblioteca: portadas, lista de juegos y menú de opciones.
#include "ui.h"
#include "../app.h"
#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace nes::ui {

namespace {

std::map<std::string, SDL_Texture*> g_covers;  // nombre -> textura; nullptr si no hay portada
ImVec2 g_optionsPos;                           // junto al juego: con mando no hay ratón del que partir

SDL_Texture* coverFor(App& app, const std::string& name) {
    auto it = g_covers.find(name);
    if (it != g_covers.end()) return it->second;
    SDL_Texture* t = nullptr;
    if (SDL_Surface* s = SDL_LoadPNG(app.coverPath(name).c_str())) {
        t = SDL_CreateTextureFromSurface(app.renderer, s);
        SDL_DestroySurface(s);
    }
    g_covers[name] = t;
    return t;
}

char lowerChar(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

// Nombre para mostrar: los guiones bajos del archivo pasan a espacios.
std::string title(std::string name) {
    std::replace(name.begin(), name.end(), '_', ' ');
    return name;
}

// Contiene sin distinguir mayúsculas; filtro vacío -> true.
bool matches(const std::string& name, const std::string& filter) {
    if (filter.empty()) return true;
    std::string a = title(name), b = title(filter);
    for (char& c : a) c = lowerChar(c);
    for (char& c : b) c = lowerChar(c);
    return a.find(b) != std::string::npos;
}

std::string lastPlayedText(std::int64_t t) {
    if (t <= 0) return "nunca";
    SDL_DateTime d{};
    SDL_TimeToDateTime(SDL_SECONDS_TO_NS(t), &d, true);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%02d/%02d/%04d", d.day, d.month, d.year);
    return buf;
}

std::string playTimeText(std::int64_t s) {
    if (s < 60) return "menos de 1 min";
    const std::int64_t hours = s / 3600;
    const std::int64_t mins = (s % 3600) / 60;
    char buf[64];
    if (hours > 0) std::snprintf(buf, sizeof buf, "%lld h %lld min", static_cast<long long>(hours), static_cast<long long>(mins));
    else std::snprintf(buf, sizeof buf, "%lld min", static_cast<long long>(mins));
    return buf;
}

// Lógica común tras el Selectable de cada juego: foco, botón X, clic derecho y jugar.
void itemCommon(App& app, const GameEntry& e, bool clicked, std::string& play, bool& openOptions) {
    if (ImGui::IsItemFocused()) {
        app.selected = e.path;
        if (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceLeft, false)) openOptions = true;  // botón X
    }
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
        app.selected = e.path;
        openOptions = true;
    }
    if (openOptions && app.selected == e.path)
        g_optionsPos = ImVec2(ImGui::GetItemRectMin().x + 24.0f, ImGui::GetItemRectMin().y + 24.0f);
    // Mando, teclado o doble clic juegan; un clic suelto del ratón solo selecciona.
    if (clicked && !ImGui::IsMouseReleased(ImGuiMouseButton_Left)) play = e.path;
}

void drawGrid(App& app, const std::vector<const GameEntry*>& view, bool appearing, const std::string& target,
              std::string& play, bool& openOptions) {
    const float scale = ImGui::GetStyle().FontScaleDpi;
    const ImVec2 cover(150.0f * scale, 150.0f * scale * 240.0f / 256.0f);
    const ImVec2 card(cover.x + 8.0f, cover.y + ImGui::GetTextLineHeight() * 2.0f + 12.0f);
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const int columns = std::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + gap) / (card.x + gap)));

    for (int i = 0; i < static_cast<int>(view.size()); ++i) {
        const GameEntry& e = *view[i];
        if (i % columns) ImGui::SameLine();
        ImGui::PushID(i);
        if (appearing && e.path == target) ImGui::SetKeyboardFocusHere();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::Selectable("##carta", e.path == app.selected, ImGuiSelectableFlags_AllowDoubleClick, card);
        itemCommon(app, e, clicked, play, openOptions);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 c0(p.x + 4.0f, p.y + 4.0f);
        const ImVec2 c1(c0.x + cover.x, c0.y + cover.y);
        if (SDL_Texture* tex = coverFor(app, e.name)) {
            dl->AddImage((ImTextureID)(intptr_t)tex, c0, c1);
        } else {
            dl->AddRectFilled(c0, c1, IM_COL32(45, 50, 70, 255));
            const char* none = "Sin portada";
            const ImVec2 ts = ImGui::CalcTextSize(none);
            dl->AddText(ImVec2(c0.x + (cover.x - ts.x) * 0.5f, c0.y + (cover.y - ts.y) * 0.5f), IM_COL32(160, 160, 170, 255), none);
        }

        // El nombre ocupa hasta dos líneas y se recorta a la carta.
        const std::string name = title(e.name);
        dl->PushClipRect(ImVec2(p.x + 4.0f, p.y), ImVec2(p.x + card.x - 4.0f, p.y + card.y), true);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(p.x + 4.0f, p.y + cover.y + 8.0f),
                    ImGui::GetColorU32(ImGuiCol_Text), name.c_str(), nullptr, cover.x);
        if (!e.problem.empty()) dl->AddText(ImVec2(c0.x, c0.y), IM_COL32(255, 90, 90, 255), "No compatible");
        dl->PopClipRect();

        if (e.favorite) dl->AddText(ImVec2(c1.x - ImGui::CalcTextSize("*").x - 2.0f, c0.y + 2.0f), IM_COL32(255, 210, 60, 255), "*");

        ImGui::PopID();
    }
}

void drawList(App& app, const std::vector<const GameEntry*>& view, bool appearing, const std::string& target,
              std::string& play, bool& openOptions) {
    const float scale = ImGui::GetStyle().FontScaleDpi;
    if (ImGui::BeginTable("##lista", 4, ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Nombre", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Mapper", ImGuiTableColumnFlags_WidthFixed, 110.0f * scale);
        ImGui::TableSetupColumn("Última vez", ImGuiTableColumnFlags_WidthFixed, 120.0f * scale);
        ImGui::TableSetupColumn("Tiempo", ImGuiTableColumnFlags_WidthFixed, 150.0f * scale);
        ImGui::TableHeadersRow();

        for (int i = 0; i < static_cast<int>(view.size()); ++i) {
            const GameEntry& e = *view[i];
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::PushID(i);
            if (appearing && e.path == target) ImGui::SetKeyboardFocusHere();

            const std::string label = (e.favorite ? "* " : "") + title(e.name);
            const bool clicked = ImGui::Selectable(label.c_str(), e.path == app.selected,
                                                   ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick);
            itemCommon(app, e, clicked, play, openOptions);

            ImGui::TableSetColumnIndex(1);
            if (!e.problem.empty()) ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "No compatible");
            else ImGui::Text("%d", e.mapper);

            ImGui::TableSetColumnIndex(2);
            ImGui::TextUnformatted(lastPlayedText(e.lastPlayed).c_str());

            ImGui::TableSetColumnIndex(3);
            if (e.playSeconds == 0) ImGui::TextUnformatted("-");
            else ImGui::TextUnformatted(playTimeText(e.playSeconds).c_str());

            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}

} // namespace

void releaseCovers() {
    for (auto& kv : g_covers) {
        if (kv.second) SDL_DestroyTexture(kv.second);
    }
    g_covers.clear();
}

void drawLibrary(App& app) {
    static char search[64] = "";
    static bool onlyFavorites = false;
    static int lastDrawn = -10;
    static bool lastGrid = true;
    // "Aparecer" incluye cambiar entre cuadrícula y lista: en ambos casos hay que devolver el foco al juego.
    const bool appearing = ImGui::GetFrameCount() - lastDrawn > 1 || lastGrid != app.config.libraryGrid;
    lastDrawn = ImGui::GetFrameCount();
    lastGrid = app.config.libraryGrid;
    const float scale = ImGui::GetStyle().FontScaleDpi;

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    // Siempre al fondo, para que los avisos y la pregunta de salida queden encima. Sin esquinas ni borde.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##biblioteca", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar(2);
    if (appearing) ImGui::SetWindowFocus();

    // Primera fila: búsqueda, orden, vista y favoritos.
    ImGui::SetNextItemWidth(200.0f * scale);
    ImGui::InputTextWithHint("##buscar", "Buscar...", search, sizeof search);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150.0f * scale);
    ImGui::Combo("##orden", &app.config.librarySort, "Nombre\0Última vez\0Más jugado\0");
    ImGui::SameLine();
    if (ImGui::Button(app.config.libraryGrid ? "Lista" : "Cuadrícula")) app.config.libraryGrid = !app.config.libraryGrid;
    ImGui::SameLine();
    ImGui::Checkbox("Favoritos", &onlyFavorites);

    // Segunda fila.
    if (ImGui::Button("Añadir carpeta")) app.addFolderDialog();
    ImGui::SameLine();
    if (ImGui::Button("Ajustes")) app.openSettings();
    ImGui::SameLine();
    if (ImGui::Button("Salir")) app.requestExit();

    // Vista filtrada y ordenada.
    std::vector<const GameEntry*> view;
    for (const GameEntry& e : app.library.games()) {
        if (!matches(e.name, search)) continue;
        if (onlyFavorites && !e.favorite) continue;
        view.push_back(&e);
    }
    if (app.config.librarySort == 1) {
        std::stable_sort(view.begin(), view.end(), [](const GameEntry* a, const GameEntry* b) {
            return a->lastPlayed > b->lastPlayed;
        });
    } else if (app.config.librarySort == 2) {
        std::stable_sort(view.begin(), view.end(), [](const GameEntry* a, const GameEntry* b) {
            return a->playSeconds > b->playSeconds;
        });
    }

    // Ruta al que se le da el foco al aparecer: el seleccionado si sigue visible, si no el primero.
    std::string target;
    for (const GameEntry* e : view) {
        if (e->path == app.selected) {
            target = app.selected;
            break;
        }
    }
    if (target.empty() && !view.empty()) target = view.front()->path;

    // Zona central. No se abre ningún juego aquí: openRom y toggleFavorite cambian los datos que recorremos.
    const float footer = ImGui::GetTextLineHeightWithSpacing() * 2.0f + ImGui::GetStyle().ItemSpacing.y * 2.0f;
    ImGui::BeginChild("##juegos", ImVec2(0.0f, -footer), ImGuiChildFlags_NavFlattened);

    std::string play, favorite;
    bool openOptions = false;

    if (app.library.games().empty()) {
        ImGui::TextWrapped("No hay juegos. Copia archivos .nes en la carpeta Roms o usa Añadir carpeta.");
    } else if (view.empty()) {
        ImGui::TextUnformatted("Nada coincide con el filtro.");
    } else if (app.config.libraryGrid) {
        drawGrid(app, view, appearing, target, play, openOptions);
    } else {
        drawList(app, view, appearing, target, play, openOptions);
    }

    ImGui::EndChild();

    // Atajos: Y o F marcan favorito; LB/RB cambian entre cuadrícula y lista.
    const bool typing = ImGui::GetIO().WantTextInput;
    if (!typing && !app.selected.empty() && (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false) || ImGui::IsKeyPressed(ImGuiKey_F, false)))
        favorite = app.selected;
    if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false))
        app.config.libraryGrid = !app.config.libraryGrid;

    // Pie: aviso o datos del juego seleccionado.
    ImGui::Separator();
    if (!app.message.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", app.message.c_str());
    } else {
        const GameEntry* sel = nullptr;
        for (const GameEntry& e : app.library.games()) {
            if (e.path == app.selected) {
                sel = &e;
                break;
            }
        }
        if (sel) {
            if (!sel->problem.empty()) {
                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s  ·  %s", title(sel->name).c_str(), sel->problem.c_str());
            } else {
                ImGui::Text("%s  ·  Mapper %d  ·  Última vez: %s", title(sel->name).c_str(), sel->mapper,
                            lastPlayedText(sel->lastPlayed).c_str());
                if (sel->lastPlayed > 0) {
                    ImGui::SameLine(0.0f, 0.0f);
                    ImGui::Text("  ·  %s", playTimeText(sel->playSeconds).c_str());
                }
            }
        } else {
            ImGui::TextUnformatted("");
        }
    }
    ImGui::TextDisabled("A Jugar   X Opciones   Y Favorito   LB/RB Lista o cuadrícula   (teclado: Enter jugar, F favorito)");

    // Menú de opciones del juego seleccionado.
    if (openOptions) ImGui::OpenPopup("##opciones");
    ImGui::SetNextWindowPos(g_optionsPos, ImGuiCond_Appearing);
    if (ImGui::BeginPopup("##opciones")) {
        const bool esFavorito = [&app]() {
            for (const GameEntry& e : app.library.games()) {
                if (e.path == app.selected) return e.favorite;
            }
            return false;
        }();
        // Cada MenuItem cierra el desplegable, así que se actúa al instante sobre app.selected.
        if (ImGui::MenuItem("Jugar")) play = app.selected;
        if (ImGui::MenuItem(esFavorito ? "Quitar de favoritos" : "Añadir a favoritos")) favorite = app.selected;
        ImGui::MenuItem("Cancelar");
        ImGui::EndPopup();
    }

    ImGui::End();

    // Acciones diferidas, fuera del recorrido.
    if (!favorite.empty()) app.toggleFavorite(favorite);
    if (!play.empty()) {
        std::string problem;
        for (const GameEntry& e : app.library.games()) {
            if (e.path == play) {
                problem = e.problem;
                break;
            }
        }
        if (!problem.empty()) app.toast(problem);
        else if (play == app.romPath) app.showScreen(Screen::Playing);  // ya está abierto: volver sin reiniciar
        else app.openRom(play);
    }
}

} // namespace nes::ui
