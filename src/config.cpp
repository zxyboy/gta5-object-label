#include "config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace config {
namespace {

Settings g_settings;
std::wstring g_directory;

std::string Trim(std::string text) {
    size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) ++start;
    size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(start, end - start);
}

std::string Lower(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    return text;
}

bool ParseBool(const std::string& value, bool fallback) {
    const std::string v = Lower(Trim(value));
    if (v == "1" || v == "true" || v == "yes" || v == "on") return true;
    if (v == "0" || v == "false" || v == "no" || v == "off") return false;
    return fallback;
}

void Clamp(Settings& settings) {
    if (settings.distance < 1.0f) settings.distance = 1.0f;
    if (settings.distance > 40.0f) settings.distance = 40.0f;
    if (settings.maxLabels < 1) settings.maxLabels = 1;
    if (settings.maxLabels > 30) settings.maxLabels = 30;
    if (settings.placeDistance < 10.0f) settings.placeDistance = 10.0f;
    if (settings.placeDistance > 150.0f) settings.placeDistance = 150.0f;
    if (settings.maxPlaces < 1) settings.maxPlaces = 1;
    if (settings.maxPlaces > 12) settings.maxPlaces = 12;
    if (settings.filter < 0 || settings.filter > 3) settings.filter = 0;
}

void Apply(Settings& settings, const std::string& key, const std::string& value) {
    if (key == "enabled") settings.enabled = ParseBool(value, settings.enabled);
    else if (key == "distance") settings.distance = std::strtof(value.c_str(), nullptr);
    else if (key == "max_labels") settings.maxLabels = std::atoi(value.c_str());
    else if (key == "place_distance") settings.placeDistance = std::strtof(value.c_str(), nullptr);
    else if (key == "max_places") settings.maxPlaces = std::atoi(value.c_str());
    else if (key == "filter") settings.filter = std::atoi(value.c_str());
    else if (key == "show_model_id") settings.showModelId = ParseBool(value, settings.showModelId);
    else if (key == "show_distance") settings.showDistance = ParseBool(value, settings.showDistance);
    else if (key == "show_unknown") settings.showUnknown = ParseBool(value, settings.showUnknown);
    else if (key == "line_of_sight") settings.lineOfSight = ParseBool(value, settings.lineOfSight);
    else if (key == "map_blips") settings.mapBlips = ParseBool(value, settings.mapBlips);
}

}  // namespace

Settings& Get() { return g_settings; }

const std::wstring& Directory() { return g_directory; }

void Load(const std::wstring& directory) {
    g_directory = directory;
    g_settings = Settings{};
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.ini";
    std::ifstream in(path);
    if (!in) {
        Save();
        return;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && static_cast<unsigned char>(line[0]) == 0xEF) continue;
        const auto comment = line.find('#');
        if (comment != std::string::npos) line.resize(comment);
        line = Trim(line);
        if (line.empty() || line[0] == '[' || line[0] == ';') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        Apply(g_settings, Lower(Trim(line.substr(0, eq))), Trim(line.substr(eq + 1)));
    }
    Clamp(g_settings);
}

void Save() {
    if (g_directory.empty()) return;
    Clamp(g_settings);
    std::filesystem::path path(g_directory);
    path /= L"ObjectLabel.ini";
    std::ofstream out(path, std::ios::out | std::ios::trunc);
    if (!out) return;
    out << "# ObjectLabel\n";
    out << "# F7 toggle   F8 filter   F9 model id   F10 unknown   F3 line of sight   F4 map icons   F11 reload\n";
    out << "# -/= distance   [/] count   E word   F5 close   F6 save\n";
    out << "# filter: 0 props, 1 props+vehicles, 2 everything, 3 vehicles\n";
    out << "# line_of_sight: 1 only what the camera can see, 0 also through walls\n";
    out << "# ObjectLabel.hash.txt: 0xHASH = English name, used before Unknown object\n";
    out << "# ObjectLabel.places.txt: x, y, z = English name, for buildings the catalog misses\n";
    out << "# place_distance: how far shop, factory, and building names show\n";
    out << "# map_blips: 1 shows custom map icons. F4 toggles this and saves it.\n";
    out << "enabled=" << (g_settings.enabled ? 1 : 0) << "\n";
    out << "distance=" << g_settings.distance << "\n";
    out << "max_labels=" << g_settings.maxLabels << "\n";
    out << "place_distance=" << g_settings.placeDistance << "\n";
    out << "max_places=" << g_settings.maxPlaces << "\n";
    out << "filter=" << g_settings.filter << "\n";
    out << "show_model_id=" << (g_settings.showModelId ? 1 : 0) << "\n";
    out << "show_distance=" << (g_settings.showDistance ? 1 : 0) << "\n";
    out << "show_unknown=" << (g_settings.showUnknown ? 1 : 0) << "\n";
    out << "line_of_sight=" << (g_settings.lineOfSight ? 1 : 0) << "\n";
    out << "map_blips=" << (g_settings.mapBlips ? 1 : 0) << "\n";
}

}  // namespace config
