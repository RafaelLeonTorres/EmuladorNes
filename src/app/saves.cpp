// Rutas y fechas de los archivos de partidas.
#include "saves.h"
#include "files.h"

#include <filesystem>
#include <system_error>

namespace nes::saves {
namespace fs = std::filesystem;

std::string slotPath(const std::string& folder, const std::string& game, int slot) {
    std::string path = folder + game + ".estado";
    if (slot > 1) path += std::to_string(slot);
    return path;
}

std::string autoPath(const std::string& folder, const std::string& game) {
    return folder + game + ".auto";
}

int latestSlot(const std::string& folder, const std::string& game) {
    int best = 1;
    bool found = false;
    fs::file_time_type newest{};
    for (int slot = 1; slot <= kSlots; ++slot) {
        std::error_code ec;
        const auto time = fs::last_write_time(toPath(slotPath(folder, game, slot)), ec);
        if (ec || (found && time <= newest)) continue;
        best = slot;
        newest = time;
        found = true;
    }
    return best;
}

bool canResume(const std::string& autoFile, const std::string& savFile) {
    std::error_code ec;
    const auto autoTime = fs::last_write_time(toPath(autoFile), ec);
    if (ec) return false;
    const auto savTime = fs::last_write_time(toPath(savFile), ec);
    return ec || savTime <= autoTime;  // sin .sav no hay nada que perder
}

} // namespace nes::saves
