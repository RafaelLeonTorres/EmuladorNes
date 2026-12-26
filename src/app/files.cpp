// Rutas UTF-8 y lectura/escritura segura de archivos.
#include "files.h"

#include <fstream>
#include <system_error>

namespace nes {

// Rutas UTF-8 <-> std::filesystem (en Windows filesystem espera UTF-16).
std::filesystem::path toPath(const std::string& s) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(s.data()), s.size()));
}

std::string toUtf8(const std::filesystem::path& p) {
    const std::u8string u = p.u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}

// Nombre del archivo sin extensión.
std::string stemOf(const std::string& path) {
    return toUtf8(toPath(path).filename().stem());
}

std::vector<u8> readFile(const std::string& path, std::size_t limit) {
    std::error_code ec;
    if (std::filesystem::file_size(toPath(path), ec) > limit) return {};
    std::ifstream f(toPath(path), std::ios::binary | std::ios::ate);
    if (!f) return {};
    const std::streamsize size = f.tellg();
    if (size <= 0 || static_cast<std::size_t>(size) > limit) return {};
    f.seekg(0);
    std::vector<u8> data(static_cast<std::size_t>(size));
    if (!f.read(reinterpret_cast<char*>(data.data()), size)) return {};
    return data;
}

// Escribe en un .tmp, comprueba el tamaño y renombra sobre el destino.
bool writeFileSafe(const std::string& path, const std::vector<u8>& bytes) {
    if (bytes.empty()) return false;
    std::error_code ec;
    const std::filesystem::path p = toPath(path);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path(), ec);
    std::filesystem::path tmp = p;
    tmp += ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        f.close();
        if (!f) return false;
    }
    if (std::filesystem::file_size(tmp, ec) != bytes.size()) {
        std::filesystem::remove(tmp, ec);
        return false;
    }
    std::filesystem::rename(tmp, p, ec);
    if (ec) {
        std::filesystem::remove(tmp, ec);
        return false;
    }
    return true;
}

} // namespace nes
