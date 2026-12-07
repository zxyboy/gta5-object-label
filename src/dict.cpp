#include "dict.hpp"

#include "log.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <utility>

namespace dict {
namespace {

struct Row {
    std::string pos;
    std::string phonetic;
    std::string chinese;
};

std::unordered_map<std::string, Row> g_rows;

std::string Lower(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    return text;
}

std::string Field(const std::string& line, size_t& pos) {
    if (pos >= line.size()) return {};
    const size_t tab = line.find('\t', pos);
    const size_t end = tab == std::string::npos ? line.size() : tab;
    std::string out = line.substr(pos, end - pos);
    pos = tab == std::string::npos ? line.size() : tab + 1;
    return out;
}

}  // namespace

int Load(const std::wstring& directory) {
    g_rows.clear();
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.dict.txt";
    std::ifstream in(path);
    if (!in) {
        modlog::Write("no ObjectLabel.dict.txt");
        return 0;
    }
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) {
            first = false;
            if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        size_t at = 0;
        std::string word = Lower(Field(line, at));
        Row row;
        row.pos = Field(line, at);
        row.phonetic = Field(line, at);
        row.chinese = Field(line, at);
        if (word.empty() || (row.chinese.empty() && row.phonetic.empty())) continue;
        g_rows.emplace(std::move(word), std::move(row));
    }
    modlog::Write("dictionary entries " + std::to_string(g_rows.size()));
    return static_cast<int>(g_rows.size());
}

Gloss Lookup(const std::string& word) {
    Gloss gloss;
    gloss.word = Lower(word);
    const auto it = g_rows.find(gloss.word);
    if (it == g_rows.end()) return gloss;
    gloss.found = true;
    gloss.pos = it->second.pos;
    gloss.phonetic = it->second.phonetic;
    gloss.chinese = it->second.chinese;
    return gloss;
}

}  // namespace dict
