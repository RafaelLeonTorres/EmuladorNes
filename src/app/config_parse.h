// Utilidades de lectura del INI, compartidas por config.cpp y config_controls.cpp.
#pragma once
#include <cctype>
#include <charconv>
#include <string>

namespace nes::ini {

inline std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Quita espacios en los extremos y el \r de líneas Windows.
inline std::string trim(const std::string& line) {
    std::string s = line;
    while (!s.empty() && (s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    return s.substr(i);
}

inline bool parseInt(const std::string& value, int& out) {
    const char* first = value.data();
    const char* last = first + value.size();
    const auto res = std::from_chars(first, last, out);
    return res.ec == std::errc() && res.ptr == last;
}

inline bool parseBool(const std::string& value, bool& out) {
    const std::string v = lower(value);
    if (v == "si" || v == "1" || v == "true") { out = true; return true; }
    if (v == "no" || v == "0" || v == "false") { out = false; return true; }
    return false;
}

} // namespace nes::ini
