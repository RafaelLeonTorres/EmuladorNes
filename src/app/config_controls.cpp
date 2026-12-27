// Config: secciones de mando, teclado y atajos.
#include "config.h"
#include "config_parse.h"

#include <algorithm>
#include <ostream>
#include <string>

namespace nes {
namespace {

using ini::lower;
using ini::parseBool;
using ini::parseInt;
using ini::trim;

// Nombres de las diez entradas, en el orden de PadIndex.
constexpr const char* kControlNames[IdxCount] = {
    "a", "b", "select", "start", "arriba", "abajo", "izquierda", "derecha", "turbo_a", "turbo_b"};

// Nombres de los atajos, en el orden de HotIndex.
constexpr const char* kHotNames[HotCount] = {"menu", "guardar", "cargar", "ranura_anterior", "ranura_siguiente",
    "pausa", "reiniciar", "avance_rapido", "captura", "pantalla_completa",
    "rebobinar", "camara_lenta", "cuadro"};

// Texto de una combinación de mando: gatillos primero, luego los botones en orden.
std::string comboText(u32 combo) {
    if (combo == 0) return "ninguno";
    std::string s;
    if (combo & kPadLT) s += "lefttrigger";
    if (combo & kPadRT) { if (!s.empty()) s += '+'; s += "righttrigger"; }
    for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b) {
        if (!(combo & padBit(static_cast<SDL_GamepadButton>(b)))) continue;
        const char* name = SDL_GetGamepadStringForButton(static_cast<SDL_GamepadButton>(b));
        if (!name) continue;
        if (!s.empty()) s += '+';
        s += name;
    }
    return s;
}

// Lee una combinación: nombres unidos con +. "ninguno" deja out en 0.
bool parseCombo(const std::string& text, u32& out) {
    if (lower(text) == "ninguno") { out = 0; return true; }
    u32 combo = 0;
    std::size_t pos = 0;
    while (true) {
        const std::size_t plus = text.find('+', pos);
        const std::string part = lower(trim(text.substr(pos, plus == std::string::npos ? std::string::npos : plus - pos)));
        if (part == "lefttrigger") combo |= kPadLT;          // los gatillos son ejes, no botones de SDL
        else if (part == "righttrigger") combo |= kPadRT;
        else {
            const SDL_GamepadButton btn = SDL_GetGamepadButtonFromString(part.c_str());
            if (btn == SDL_GAMEPAD_BUTTON_INVALID) return false;  // no toca out
            combo |= padBit(btn);
        }
        if (plus == std::string::npos) break;
        pos = plus + 1;
    }
    out = combo;
    return true;
}

} // namespace

void Config::loadControl(const std::string& section, const std::string& key, const std::string& value) {
    int i = 0;
    bool b = false;
    if (section == "mando") {
        if (key == "zona_muerta") {
            if (parseInt(value, i)) stickDeadzone = static_cast<float>(std::clamp(i, 10, 90)) / 100.0f;
        } else {
            for (int idx = 0; idx < IdxCount; ++idx) {
                if (key != kControlNames[idx]) continue;
                if (lower(value) == "ninguno") { pad[idx] = SDL_GAMEPAD_BUTTON_INVALID; break; }
                const SDL_GamepadButton btn = SDL_GetGamepadButtonFromString(value.c_str());
                if (btn != SDL_GAMEPAD_BUTTON_INVALID) pad[idx] = btn;
                break;
            }
        }
    } else if (section == "teclado") {
        for (int idx = 0; idx < IdxCount; ++idx) {
            if (key != kControlNames[idx]) continue;
            if (lower(value) == "ninguno") { keys[idx] = SDL_SCANCODE_UNKNOWN; break; }
            const SDL_Scancode sc = SDL_GetScancodeFromName(value.c_str());
            if (sc != SDL_SCANCODE_UNKNOWN) keys[idx] = sc;
            break;
        }
    } else if (section == "teclado2") {
        for (int idx = 0; idx < IdxCount; ++idx) {
            if (key != kControlNames[idx]) continue;
            if (lower(value) == "ninguno") { keys2[idx] = SDL_SCANCODE_UNKNOWN; break; }
            const SDL_Scancode sc = SDL_GetScancodeFromName(value.c_str());
            if (sc != SDL_SCANCODE_UNKNOWN) keys2[idx] = sc;
            break;
        }
    } else if (section == "controles") {
        if (key == "intercambiar_mandos") {
            if (parseBool(value, b)) swapPads = b;
        } else if (key == "turbos_por_segundo") {
            if (parseInt(value, i) && (i == 10 || i == 15 || i == 20 || i == 30)) turboHz = i;
        } else if (key == "direcciones_opuestas") {
            if (parseBool(value, b)) allowOpposite = b;
        }
    } else if (section == "atajos") {
        for (int h = 0; h < HotCount; ++h) {
            if (key != kHotNames[h]) continue;
            if (lower(value) == "ninguno") { hotKeys[h] = SDL_SCANCODE_UNKNOWN; break; }
            const SDL_Scancode sc = SDL_GetScancodeFromName(value.c_str());
            if (sc != SDL_SCANCODE_UNKNOWN) hotKeys[h] = sc;
            break;
        }
    } else if (section == "atajos_mando") {
        for (int h = 0; h < HotCount; ++h) {
            if (key != kHotNames[h]) continue;
            u32 combo = 0;
            if (parseCombo(value, combo)) hotPad[h] = combo;
            break;
        }
    }
}

void Config::saveControls(std::ostream& out) const {
    out << "; Mando\n[mando]\n";
    out << "; Nombres: a b x y back start leftshoulder rightshoulder dpup dpdown dpleft dpright leftstick rightstick\n";
    out << "zona_muerta = " << static_cast<int>(stickDeadzone * 100.0f + 0.5f) << '\n';
    for (int idx = 0; idx < IdxCount; ++idx) {
        const char* name = SDL_GetGamepadStringForButton(pad[idx]);
        out << kControlNames[idx] << " = " << (name && *name ? name : "ninguno") << '\n';
    }
    out << '\n';

    out << "; Teclado\n[teclado]\n";
    for (int idx = 0; idx < IdxCount; ++idx) {
        const char* name = SDL_GetScancodeName(keys[idx]);
        out << kControlNames[idx] << " = " << (name && *name ? name : "ninguno") << '\n';
    }
    out << '\n';

    out << "; Teclado del jugador 2\n[teclado2]\n";
    for (int idx = 0; idx < IdxCount; ++idx) {
        const char* name = SDL_GetScancodeName(keys2[idx]);
        out << kControlNames[idx] << " = " << (name && *name ? name : "ninguno") << '\n';
    }
    out << '\n';

    out << "; Controles\n[controles]\n";
    out << "intercambiar_mandos = " << (swapPads ? "si" : "no") << '\n';
    out << "turbos_por_segundo = " << turboHz << '\n';
    out << "direcciones_opuestas = " << (allowOpposite ? "si" : "no") << "\n\n";

    out << "; Atajos de teclado\n[atajos]\n";
    for (int h = 0; h < HotCount; ++h) {
        const char* name = SDL_GetScancodeName(hotKeys[h]);
        out << kHotNames[h] << " = " << (name && *name ? name : "ninguno") << '\n';
    }
    out << '\n';

    out << "; Atajos de mando\n[atajos_mando]\n";
    out << "; Hasta dos botones unidos con +. Gatillos: lefttrigger righttrigger\n";
    for (int h = 0; h < HotCount; ++h) {
        out << kHotNames[h] << " = " << comboText(hotPad[h]) << '\n';
    }
}

} // namespace nes
