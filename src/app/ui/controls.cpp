// Pestañas Controles y Atajos de la pantalla de ajustes.
#include "ui.h"
#include "../app.h"
#include <imgui.h>
#include <initializer_list>
#include <string>
#include <utility>

namespace nes::ui {
namespace {

// Lo que se está reasignando: tabla (0 botones, 1 atajos), fila y columna.
struct Pending { int table = -1, row = 0, column = 0; };
Pending pending;

const char* const kButtonRows[IdxCount] = {"A", "B", "Select", "Start", "Arriba", "Abajo", "Izquierda", "Derecha", "Turbo A", "Turbo B"};
const char* const kHotRows[HotCount] = {"Menú de pausa", "Guardar estado", "Cargar estado", "Ranura anterior", "Ranura siguiente",
    "Pausa", "Reiniciar", "Avance rápido", "Captura", "Pantalla completa",
    "Rebobinar", "Cámara lenta", "Avanzar un cuadro"};

// Nombre según la distribución del teclado (en uno en español, la Ñ se llama Ñ).
std::string keyText(SDL_Scancode sc) {
    if (sc == SDL_SCANCODE_UNKNOWN) return "—";
    const std::string name = SDL_GetKeyName(SDL_GetKeyFromScancode(sc, SDL_KMOD_NONE, false));
    static const std::pair<const char*, const char*> kSpanish[] = {
        {"Return", "Enter"}, {"Escape", "Esc"}, {"Space", "Espacio"}, {"Backspace", "Retroceso"}, {"Delete", "Supr"},
        {"Left Shift", "Shift izq."}, {"Right Shift", "Shift der."}, {"Left Ctrl", "Ctrl izq."}, {"Right Ctrl", "Ctrl der."},
        {"Up", "Flecha arriba"}, {"Down", "Flecha abajo"}, {"Left", "Flecha izq."}, {"Right", "Flecha der."}};
    for (const auto& [english, spanish] : kSpanish)
        if (name == english) return spanish;
    return name.empty() ? "—" : name;
}

std::string buttonText(SDL_GamepadButton b) {
    switch (b) {
        case SDL_GAMEPAD_BUTTON_SOUTH: return "A";
        case SDL_GAMEPAD_BUTTON_EAST: return "B";
        case SDL_GAMEPAD_BUTTON_WEST: return "X";
        case SDL_GAMEPAD_BUTTON_NORTH: return "Y";
        case SDL_GAMEPAD_BUTTON_BACK: return "Vista";
        case SDL_GAMEPAD_BUTTON_GUIDE: return "Guía";
        case SDL_GAMEPAD_BUTTON_START: return "Menú";
        case SDL_GAMEPAD_BUTTON_LEFT_STICK: return "L3";
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return "R3";
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return "LB";
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return "RB";
        case SDL_GAMEPAD_BUTTON_DPAD_UP: return "Cruceta arriba";
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return "Cruceta abajo";
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return "Cruceta izq.";
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return "Cruceta der.";
        case SDL_GAMEPAD_BUTTON_INVALID: return "—";
        default: {
            const char* s = SDL_GetGamepadStringForButton(b);
            return s ? s : "—";
        }
    }
}

// Un atajo de mando puede llevar los dos gatillos además de botones.
std::string comboText(u32 combo) {
    if (combo == 0) return "—";
    std::string out;
    if (combo & kPadLT) out += "LT";
    if (combo & kPadRT) { if (!out.empty()) out += " + "; out += "RT"; }
    for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b) {
        if (!(combo & padBit(static_cast<SDL_GamepadButton>(b)))) continue;
        if (!out.empty()) out += " + ";
        out += buttonText(static_cast<SDL_GamepadButton>(b));
    }
    return out;
}

// Cabecera sin foco: con mando no hay que pasar por ella.
void header(std::initializer_list<const char*> names) {
    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
    int column = 0;
    for (const char* name : names) {
        ImGui::TableSetColumnIndex(column++);
        ImGui::TextUnformatted(name);
    }
}

// Muestra el control actual; al pulsarla se empieza a capturar.
void cell(App& app, int table, int row, int column, Capture kind, const std::string& text) {
    ImGui::TableSetColumnIndex(column);
    const bool waiting = pending.table == table && pending.row == row && pending.column == column;
    const std::string shown = waiting ? "Pulsa... (" + std::to_string(app.input.captureSecondsLeft()) + ")" : text;
    const std::string label = shown + "###" + std::to_string(table) + "-" + std::to_string(row) + "-" + std::to_string(column);
    if (ImGui::Selectable(label.c_str(), waiting) && app.input.capturing() == Capture::None) {
        app.input.beginCapture(kind);
        pending = {table, row, column};
    }
}

// Guarda en config lo capturado y termina la espera.
void applyCapture(App& app) {
    Captured got;
    if (!app.input.takeCaptured(got)) {
        if (app.input.capturing() == Capture::None) pending.table = -1;
        return;
    }
    if (!got.cancelled && pending.table >= 0) {
        const std::size_t row = static_cast<std::size_t>(pending.row);
        if (pending.table == 0) {
            if (pending.column == 1) app.config.keys[row] = got.key;
            else if (pending.column == 2) app.config.pad[row] = got.button;
            else if (pending.column == 3) app.config.keys2[row] = got.key;
        } else {
            if (pending.column == 1) app.config.hotKeys[row] = got.key;
            else if (pending.column == 2) app.config.hotPad[row] = got.combo;
        }
    }
    pending.table = -1;
}

} // namespace

void drawControlsTab(App& app) {
    applyCapture(app);
    Config& c = app.config;
    // Con desplazamiento propio, dejando sitio para el botón Volver.
    ImGui::BeginChild("##controles", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + 2 * ImGui::GetStyle().ItemSpacing.y)), ImGuiChildFlags_NavFlattened);

    const int count = app.input.padCount();
    const int first = c.swapPads ? 1 : 0;
    std::string p1 = "Jugador 1: teclado";
    if (first < count) p1 += " y " + std::string(app.input.padName(first));
    std::string p2 = "Jugador 2: teclado del jugador 2";
    if (1 - first < count) p2 += " y " + std::string(app.input.padName(1 - first));
    ImGui::TextWrapped("%s", p1.c_str());
    ImGui::TextWrapped("%s", p2.c_str());

    ImGui::Checkbox("Intercambiar mandos", &c.swapPads);
    int dz = static_cast<int>(c.stickDeadzone * 100.0f + 0.5f);
    if (ImGui::SliderInt("Zona muerta", &dz, 10, 90, "%d%%", ImGuiSliderFlags_AlwaysClamp))
        c.stickDeadzone = static_cast<float>(dz) / 100.0f;

    const int rates[4] = {10, 15, 20, 30};
    int rate = c.turboHz == 10 ? 0 : c.turboHz == 20 ? 2 : c.turboHz == 30 ? 3 : 1;
    if (ImGui::Combo("Turbo", &rate, "10 por segundo\0" "15 por segundo\0" "20 por segundo\0" "30 por segundo\0"))
        c.turboHz = rates[rate];

    ImGui::Checkbox("Permitir arriba+abajo e izquierda+derecha", &c.allowOpposite);

    if (ImGui::BeginTable("##botones", 4, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg)) {
        header({"Botón", "Teclado J1", "Mando", "Teclado J2"});
        for (int i = 0; i < IdxCount; ++i) {
            const auto n = static_cast<std::size_t>(i);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(kButtonRows[i]);
            cell(app, 0, i, 1, Capture::Key, keyText(c.keys[n]));
            cell(app, 0, i, 2, Capture::Button, buttonText(c.pad[n]));
            cell(app, 0, i, 3, Capture::Key, keyText(c.keys2[n]));
        }
        ImGui::EndTable();
    }

    if (ImGui::Button("Restablecer controles")) {
        const Config def;
        c.keys = def.keys;
        c.keys2 = def.keys2;
        c.pad = def.pad;
        c.stickDeadzone = def.stickDeadzone;
        c.turboHz = def.turboHz;
        c.swapPads = def.swapPads;
        c.allowOpposite = def.allowOpposite;
    }

    ImGui::TextDisabled("Esc cancela, Supr quita la asignación.");
    ImGui::EndChild();
}

void drawHotkeysTab(App& app) {
    applyCapture(app);
    Config& c = app.config;
    ImGui::BeginChild("##atajos", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + 2 * ImGui::GetStyle().ItemSpacing.y)), ImGuiChildFlags_NavFlattened);

    ImGui::TextUnformatted("Esc siempre abre el menú.");

    if (ImGui::BeginTable("##atajos_tabla", 3, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg)) {
        header({"Acción", "Teclado", "Mando"});
        for (int i = 0; i < HotCount; ++i) {
            const auto n = static_cast<std::size_t>(i);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(kHotRows[i]);
            cell(app, 1, i, 1, Capture::Key, keyText(c.hotKeys[n]));
            cell(app, 1, i, 2, Capture::Combo, comboText(c.hotPad[n]));
        }
        ImGui::EndTable();
    }

    if (ImGui::Button("Restablecer atajos")) {
        const Config def;
        c.hotKeys = def.hotKeys;
        c.hotPad = def.hotPad;
    }

    ImGui::TextDisabled("Esc cancela, Supr quita la asignación.");
    ImGui::EndChild();
}

} // namespace nes::ui
