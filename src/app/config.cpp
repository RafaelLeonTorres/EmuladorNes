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
            } else if (key == "aspecto_tv") {
                if (parseBool(value, b)) tvAspect = b;
            } else if (key == "suavizado") {
                if (parseBool(value, b)) smooth = b;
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
                    const SDL_GamepadButton btn = SDL_GetGamepadButtonFromString(value.c_str());
                    if (btn != SDL_GAMEPAD_BUTTON_INVALID) pad[idx] = btn;
                    break;
                }
            }
        } else if (section == "teclado") {
            for (int idx = 0; idx < IdxCount; ++idx) {
                if (key != kControlNames[idx]) continue;
                const SDL_Scancode sc = SDL_GetScancodeFromName(value.c_str());
                if (sc != SDL_SCANCODE_UNKNOWN) keys[idx] = sc;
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
    out << "aspecto_tv = " << (tvAspect ? "si" : "no") << '\n';
    out << "suavizado = " << (smooth ? "si" : "no") << "\n\n";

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
        out << kControlNames[idx] << " = " << (name ? name : "") << '\n';
    }
    out << '\n';

    out << "; Teclado\n[teclado]\n";
    for (int idx = 0; idx < IdxCount; ++idx) {
        const char* name = SDL_GetScancodeName(keys[idx]);
        out << kControlNames[idx] << " = " << (name ? name : "") << '\n';
    }

    return static_cast<bool>(out);
}

} // namespace nes
