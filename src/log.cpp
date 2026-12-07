#include "log.hpp"

#include <filesystem>
#include <fstream>

namespace modlog {
namespace {
std::ofstream g_file;
}

void Open(const std::wstring& directory) {
    g_file.close();
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.log";
    g_file.open(path, std::ios::out | std::ios::trunc);
}

void Write(const std::string& line) {
    if (!g_file.is_open()) return;
    g_file << line << '\n';
    g_file.flush();
}

}  // namespace modlog
