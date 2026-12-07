#include "log.hpp"

#include <filesystem>
#include <fstream>
#include <mutex>

namespace modlog {
namespace {
std::ofstream g_file;
std::mutex g_mu;
}

void Open(const std::wstring& directory) {
    std::lock_guard<std::mutex> lock(g_mu);
    g_file.close();
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.log";
    g_file.open(path, std::ios::out | std::ios::trunc);
}

void Write(const std::string& line) {
    std::lock_guard<std::mutex> lock(g_mu);
    if (!g_file.is_open()) return;
    g_file << line << '\n';
    g_file.flush();
}

}  // namespace modlog
