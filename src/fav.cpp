#include "fav.hpp"

#include "log.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fav {
namespace {

std::vector<Favorite> g_items;
std::unordered_set<std::string> g_words;
std::wstring g_directory;

std::string Lower(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    return text;
}

std::string Csv(const std::string& text) {
    bool plain = true;
    for (char c : text) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') plain = false;
    }
    if (plain) return text;
    std::string out = "\"";
    for (char c : text) {
        if (c == '"') out += "\"\"";
        else out.push_back(c);
    }
    out.push_back('"');
    return out;
}

std::vector<std::string> CsvRow(const std::string& line) {
    std::vector<std::string> fields;
    std::string cur;
    bool quote = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quote) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    cur.push_back('"');
                    ++i;
                } else {
                    quote = false;
                }
            } else {
                cur.push_back(c);
            }
        } else if (c == '"') {
            quote = true;
        } else if (c == ',') {
            fields.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    fields.push_back(cur);
    return fields;
}

std::string Field(const std::vector<std::string>& fields, size_t index) {
    if (index >= fields.size()) return {};
    return fields[index];
}

bool Save() {
    if (g_directory.empty()) return false;
    std::filesystem::path path(g_directory);
    path /= L"ObjectLabel.favorites.csv";
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        modlog::Write("could not write ObjectLabel.favorites.csv");
        return false;
    }
    out << "\xEF\xBB\xBF";
    out << "word,level,pos,phonetic,chinese,object\n";
    for (const Favorite& item : g_items) {
        out << Csv(item.word) << ',' << Csv(item.level) << ',' << Csv(item.pos) << ','
            << Csv(item.phonetic) << ',' << Csv(item.chinese) << ',' << Csv(item.object) << '\n';
    }
    return true;
}

}  // namespace

int Load(const std::wstring& directory) {
    g_directory = directory;
    g_items.clear();
    g_words.clear();
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.favorites.csv";
    std::ifstream in(path);
    if (!in) return 0;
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
        if (line.empty()) continue;
        const std::vector<std::string> fields = CsvRow(line);
        Favorite item;
        item.word = Lower(Field(fields, 0));
        if (item.word.empty() || item.word == "word") continue;
        item.level = Field(fields, 1);
        item.pos = Field(fields, 2);
        item.phonetic = Field(fields, 3);
        item.chinese = Field(fields, 4);
        item.object = Field(fields, 5);
        if (!g_words.insert(item.word).second) continue;
        g_items.push_back(std::move(item));
    }
    modlog::Write("favorites " + std::to_string(g_items.size()));
    return static_cast<int>(g_items.size());
}

bool Has(const std::string& word) { return g_words.find(Lower(word)) != g_words.end(); }

int Add(const Favorite& item) {
    Favorite stored = item;
    stored.word = Lower(stored.word);
    if (stored.word.empty()) return 0;
    if (!g_words.insert(stored.word).second) return 0;
    g_items.push_back(stored);
    if (!Save()) {
        g_items.pop_back();
        g_words.erase(stored.word);
        return -1;
    }
    return 1;
}

int Count() { return static_cast<int>(g_items.size()); }

}  // namespace fav
