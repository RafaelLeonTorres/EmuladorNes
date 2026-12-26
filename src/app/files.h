// Archivos con rutas UTF-8 (std::filesystem en Windows espera UTF-16).
#pragma once
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>
#include "../core/common.h"

namespace nes {

std::filesystem::path toPath(const std::string& utf8);
std::string toUtf8(const std::filesystem::path& p);
std::string stemOf(const std::string& path);                                // nombre sin extensión
std::vector<u8> readFile(const std::string& path, std::size_t limit);       // vacío si falta, falla o pasa del límite
bool writeFileSafe(const std::string& path, const std::vector<u8>& bytes);  // .tmp + renombrar; crea la carpeta

} // namespace nes
