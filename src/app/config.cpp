// Implementación de Config: INI con std::filesystem para rutas UTF-8.
#include "config.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <string>

namespace nes {
namespace {

// Nombres de las diez entradas, en el orden de PadIndex.
constexpr const char* kControlNames[IdxCount] = {
    "a", "b", "select", "start", "arriba", "abajo", "izquierda", "derecha", "turbo_a", "turbo_b"};

// Nombres de los atajos, en el orden de HotIndex.
constexpr const char* kHotNames[HotCount] = {"menu", "guardar", "cargar", "ranura_anterior", "ranura_siguiente",
    "pausa", "reiniciar", "avance_rapido", "captura", "pantalla_completa"};

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Quita espacios en los extremos y el \r de líneas Windows.
std::string trim(const std::string& line) {
    std::string s = line;
    while (!s.empty() && (s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    return s.substr(i);
}

bool parseInt(const std::string& value, int& out) {
    const char* first = value.data();
    const char* last = first + value.size();
    const auto res = std::from_chars(first, last, out);
    return res.ec == std::errc() && res.ptr == last;
}

bool parseBool(const std::string& value, bool& out) {
    const std::string v = lower(value);
    if (v == "si" || v == "1" || v == "true") { out = true; return true; }
    if (v == "no" || v == "0" || v == "false") { out = false; return true; }
    return false;
}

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

bool Config::load(const std::string& path) {
    const std::filesystem::path p(std::u8string(reinterpret_cast<const char8_t*>(path.c_str())));
    std::ifstream in(p);
    if (!in) return false;

    romFolders.clear();

    std::string section;
    std::string line;
    while (std::getline(in, line)) {
        if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);  // BOM de algunos editores de Windows
        line = trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;

        if (line.front() == '[' && line.back() == ']') {
            section = lower(line.substr(1, line.size() - 2));
            continue;
        }

        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = lower(trim(line.substr(0, eq)));
        const std::string value = trim(line.substr(eq + 1));
        if (value.empty()) continue;

        int i = 0;
        bool b = false;
        if (section == "video") {
            if (key == "escala") {
                if (parseInt(value, i)) windowScale = std::clamp(i, 1, 6);
            } else if (key == "pantalla_completa") {
                if (parseBool(value, b)) fullscreen = b;
            } else if (key == "ajuste") {
                const std::string v = lower(value);
                if (v == "ajustar") scaleMode = 0;
                else if (v == "entero") scaleMode = 1;
                else if (v == "estirar") scaleMode = 2;
            } else if (key == "aspecto") {
                const std::string v = lower(value);
                if (v == "tv") aspect = 0;
                else if (v == "4:3") aspect = 1;
                else if (v == "cuadrado") aspect = 2;
            } else if (key == "recorte") {
                const std::string v = lower(value);
                if (v == "no") overscan = 0;
                else if (v == "vertical") overscan = 1;
                else if (v == "todo") overscan = 2;
            } else if (key == "filtro") {
                const std::string v = lower(value);
                if (v == "exacto") filter = 0;
                else if (v == "nitido") filter = 1;
                else if (v == "lineal") filter = 2;
            } else if (key == "escalador") {
                const std::string v = lower(value);
                if (v == "no") upscale = 1;
                else if (v == "scale2x") upscale = 2;
                else if (v == "scale3x") upscale = 3;
            } else if (key == "lineas_tv") {
                if (parseBool(value, b)) scanlines = b;
            } else if (key == "mascara_crt") {
                if (parseBool(value, b)) crtMask = b;
            } else if (key == "limite_sprites") {
                if (parseBool(value, b)) spriteLimit = b;
            } else if (key == "mostrar_fps") {
                if (parseBool(value, b)) showFps = b;
            } else if (key == "paleta") {
                palette = value;
            } else if (key == "aspecto_tv") {  // clave antigua: true = televisor, false = cuadrado
                if (parseBool(value, b)) aspect = b ? 0 : 2;
            } else if (key == "suavizado") {   // clave antigua: true = lineal, false = exacto
                if (parseBool(value, b)) filter = b ? 2 : 0;
            }
        } else if (section == "audio") {
            if (key == "volumen") {
                if (parseInt(value, i)) volume = static_cast<float>(std::clamp(i, 0, 100)) / 100.0f;
            } else if (key == "latencia_ms") {
                if (parseInt(value, i)) audioLatencyMs = std::clamp(i, 20, 200);
            }
        } else if (section == "general") {
            if (key == "pausar_sin_foco") {
                if (parseBool(value, b)) pauseOnFocusLoss = b;
            } else if (key == "confirmar_salida") {
                if (parseBool(value, b)) confirmExit = b;
            } else if (key == "guardado_al_salir") {
                if (parseBool(value, b)) autoSave = b;
            } else if (key == "al_abrir") {
                const std::string v = lower(value);
                if (v == "biblioteca") startInLibrary = true;
                else if (v == "juego") startInLibrary = false;
            }
        } else if (section == "biblioteca") {
            if (key == "vista") {
                const std::string v = lower(value);
                if (v == "cuadricula") libraryGrid = true;
                else if (v == "lista") libraryGrid = false;
            } else if (key == "orden") {
                if (parseInt(value, i)) librarySort = std::clamp(i, 0, 2);
            } else if (key == "carpeta") {
                romFolders.push_back(value);   // puede repetirse: una línea por carpeta
            }
        } else if (section == "juego") {
            if (key == "ultima_rom") lastRom = value;
        } else if (section == "mando") {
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
    return true;
}

bool Config::save(const std::string& path) const {
    const std::filesystem::path p(std::u8string(reinterpret_cast<const char8_t*>(path.c_str())));
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    out << "; Configuración del emulador\n\n";

    out << "; General\n[general]\n";
    out << "pausar_sin_foco = " << (pauseOnFocusLoss ? "si" : "no") << '\n';
    out << "confirmar_salida = " << (confirmExit ? "si" : "no") << '\n';
    out << "guardado_al_salir = " << (autoSave ? "si" : "no") << '\n';
    out << "al_abrir = " << (startInLibrary ? "biblioteca" : "juego") << "\n\n";

    out << "; Biblioteca\n[biblioteca]\n";
    out << "vista = " << (libraryGrid ? "cuadricula" : "lista") << '\n';
    out << "orden = " << librarySort << '\n';
    for (const std::string& folder : romFolders) out << "carpeta = " << folder << '\n';
    out << '\n';

    out << "; Video\n[video]\n";
    out << "escala = " << windowScale << '\n';
    out << "pantalla_completa = " << (fullscreen ? "si" : "no") << '\n';
    static const char* kScaleMode[3] = {"ajustar", "entero", "estirar"};
    static const char* kAspect[3] = {"tv", "4:3", "cuadrado"};
    static const char* kOverscan[3] = {"no", "vertical", "todo"};
    static const char* kFilter[3] = {"exacto", "nitido", "lineal"};
    static const char* kUpscale[3] = {"no", "scale2x", "scale3x"};
    out << "ajuste = " << kScaleMode[scaleMode] << '\n';
    out << "aspecto = " << kAspect[aspect] << '\n';
    out << "recorte = " << kOverscan[overscan] << '\n';
    out << "filtro = " << kFilter[filter] << '\n';
    out << "escalador = " << kUpscale[upscale - 1] << '\n';
    out << "lineas_tv = " << (scanlines ? "si" : "no") << '\n';
    out << "mascara_crt = " << (crtMask ? "si" : "no") << '\n';
    out << "paleta = " << palette << '\n';
    out << "limite_sprites = " << (spriteLimit ? "si" : "no") << '\n';
    out << "mostrar_fps = " << (showFps ? "si" : "no") << "\n\n";

    out << "; Audio\n[audio]\n";
    out << "volumen = " << static_cast<int>(volume * 100.0f + 0.5f) << '\n';
    out << "latencia_ms = " << audioLatencyMs << "\n\n";

    out << "; Juego\n[juego]\n";
    out << "ultima_rom = " << lastRom << "\n\n";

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

    return static_cast<bool>(out);
}

} // namespace nes
