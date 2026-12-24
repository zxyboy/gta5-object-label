#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace csv {

// Close and check the sibling file before replacing a player's existing data.
template <class Write>
bool Replace(const std::filesystem::path& path, Write write) {
    auto temp = path;
    temp += ".tmp";
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    write(out);
    out.close();
    std::error_code ec;
    if (out) {
        std::filesystem::rename(temp, path, ec);
        if (!ec) return true;
        // Windows rename will not overwrite an existing file.
        auto backup = path;
        backup += ".bak";
        std::filesystem::remove(backup, ec);
        ec.clear();
        std::filesystem::rename(path, backup, ec);
        if (!ec) {
            std::filesystem::rename(temp, path, ec);
            if (!ec) {
                std::filesystem::remove(backup, ec);
                return true;
            }
            std::error_code restore;
            std::filesystem::rename(backup, path, restore);
        }
    }
    std::filesystem::remove(temp, ec);
    return false;
}

inline std::string Quote(const std::string& text) {
    if (text.find_first_of(",\"\r\n") == std::string::npos) return text;
    std::string out = "\"";
    for (char c : text) {
        if (c == '"') out.push_back('"');
        out.push_back(c);
    }
    return out + '"';
}

inline std::vector<std::string> Row(const std::string& line) {
    std::vector<std::string> fields(1);
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                fields.back().push_back('"');
                ++i;
            } else quoted = !quoted;
        } else if (!quoted && c == ',') {
            fields.emplace_back();
        } else {
            fields.back().push_back(c);
        }
    }
    return fields;
}

}  // namespace csv
