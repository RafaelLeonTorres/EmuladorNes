// Menú de selección de ROMs dibujado con SDL.
#include "menu.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace nes {
namespace {

// Texto para SDL_RenderDebugText: solo ASCII. Cada carácter UTF-8 multibyte
// se convierte en un único '?'; los bytes de continuación (0x80-0xBF) se omiten.
std::string ascii(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (c >= 0x80 && c <= 0xBF) continue;  // byte de continuación UTF-8
        char ch = (c < 0x20 || c > 0x7E) ? '?' : static_cast<char>(c);
        if (out.size() < 58) out += ch;
    }
    return out;
}

std::string lower(const std::string& s) {
    std::string out = s;
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// En Windows path::string() usa la página de códigos local y puede lanzar
// excepción; u8string siempre da UTF-8.
std::string utf8(const std::filesystem::path& p) {
    const std::u8string u = p.u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}

bool isNes(const std::filesystem::path& p) {
    return lower(utf8(p.extension())) == ".nes";  // el llamador ya filtró no-archivos
}

} // namespace

void RomMenu::scan(const std::string& folder) {
    std::string selected;
    if (!roms_.empty() && index_ >= 0 && static_cast<std::size_t>(index_) < roms_.size())
        selected = roms_[static_cast<std::size_t>(index_)].path;

    roms_.clear();

    std::error_code ec;
    std::filesystem::path dir(std::u8string(reinterpret_cast<const char8_t*>(folder.c_str())));  // UTF-8 -> path
    if (!std::filesystem::is_directory(dir, ec)) { index_ = 0; return; }

    std::filesystem::recursive_directory_iterator it(
        dir, std::filesystem::directory_options::skip_permission_denied, ec);
    if (ec) { index_ = 0; return; }
    std::filesystem::recursive_directory_iterator end;
    while (it != end) {
        const auto& entry = *it;
        std::error_code fec;
        if (entry.is_regular_file(fec) && !fec && isNes(entry.path())) {  // sin excepciones si el entry desaparece
            Entry e;
            e.path = utf8(entry.path());   // ruta UTF-8
            e.name = utf8(entry.path().stem());  // nombre sin extensión
            roms_.push_back(std::move(e));
        }
        it.increment(ec);
        if (ec) break;
    }

    std::sort(roms_.begin(), roms_.end(), [](const Entry& a, const Entry& b) {
        return lower(a.name) < lower(b.name);
    });

    index_ = 0;
    select(selected);
}

void RomMenu::select(const std::string& path) {
    if (path.empty()) return;
    for (std::size_t i = 0; i < roms_.size(); ++i) {
        if (roms_[i].path == path) {
            index_ = static_cast<int>(i);
            return;
        }
    }
}

std::string RomMenu::update(const Actions& actions) {
    const int n = static_cast<int>(roms_.size());
    if (n == 0) return "";
    if (index_ < 0 || index_ >= n) index_ = 0;

    if (actions.up) {
        index_ = (index_ == 0) ? n - 1 : index_ - 1;
    } else if (actions.down) {
        index_ = (index_ == n - 1) ? 0 : index_ + 1;
    }
    // pageUp/pageDown se aplican aparte: si vienen juntas con up/down gana el salto de página.
    if (actions.pageUp) {
        index_ -= 10;
        if (index_ < 0) index_ = 0;
    } else if (actions.pageDown) {
        index_ += 10;
        if (index_ >= n) index_ = n - 1;
    }

    if (actions.accept) return roms_[static_cast<std::size_t>(index_)].path;
    return "";
}

void RomMenu::draw(SDL_Renderer* r, const Input& input, const std::string& message) const {
    SDL_SetRenderLogicalPresentation(r, 512, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColor(r, 12, 14, 34, 255);
    SDL_RenderClear(r);

    // Título escalado x3 (cada carácter de DebugText mide 8x8 px).
    SDL_SetRenderScale(r, 3.0f, 3.0f);
    SDL_SetRenderDrawColor(r, 110, 190, 255, 255);
    SDL_RenderDebugText(r, 8, 7, "EMULADOR NES");
    SDL_SetRenderScale(r, 1.0f, 1.0f);

    const int n = static_cast<int>(roms_.size());
    if (n == 0) {
        SDL_SetRenderDrawColor(r, 190, 195, 215, 255);
        SDL_RenderDebugText(r, 32, 70, "No hay juegos todavia.");
        // Se parte en dos líneas para que quepa en 512 px (64 chars por línea).
        SDL_RenderDebugText(r, 32, 84, "Copia archivos .nes en la carpeta Roms");
        SDL_RenderDebugText(r, 32, 98, "o arrastra uno a esta ventana.");
    } else {
        int idx = index_;
        if (idx < 0 || idx >= n) idx = 0;

        // Ventana de hasta 32 filas con la selección centrada cuando hay más.
        int first = 0;
        if (n > 32) {
            first = idx - 15;
            if (first < 0) first = 0;
            if (first + 32 > n) first = n - 32;
        }
        int last = std::min(n, first + 32);

        for (int i = first; i < last; ++i) {
            const int y = 70 + (i - first) * 11;
            if (i == idx) {
                SDL_SetRenderDrawColor(r, 40, 90, 200, 255);
                SDL_FRect bg = {24, static_cast<float>(y - 1), 464, 11};  // de x=24 a x=488
                SDL_RenderFillRect(r, &bg);
                SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
            } else {
                SDL_SetRenderDrawColor(r, 190, 195, 215, 255);
            }
            SDL_RenderDebugText(r, 32, static_cast<float>(y), ascii(roms_[static_cast<std::size_t>(i)].name).c_str());
        }
    }

    // Pie: mando conectado o aviso de teclado.
    if (input.padCount() > 0) {
        std::string pad = ascii("Mando: " + std::string(input.padName(0)));
        SDL_SetRenderDrawColor(r, 120, 220, 140, 255);
        SDL_RenderDebugText(r, 8, 432, pad.c_str());
    } else {
        SDL_SetRenderDrawColor(r, 190, 195, 215, 255);
        SDL_RenderDebugText(r, 8, 432, "Conecta un mando Xbox o usa el teclado");
    }

    SDL_SetRenderDrawColor(r, 190, 195, 215, 255);
    SDL_RenderDebugText(r, 8, 450, "A / Enter: jugar    B / Esc: volver    LB+RB: abrir este menu");

    if (!message.empty()) {
        SDL_SetRenderDrawColor(r, 255, 220, 90, 255);
        SDL_RenderDebugText(r, 8, 414, ascii(message).c_str());
    }

    SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
}

} // namespace nes
