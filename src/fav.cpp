#include "fav.hpp"

#include "csv.hpp"
#include "log.hpp"

#include <algorithm>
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

std::string Field(const std::vector<std::string>& fields, size_t index) {
    if (index >= fields.size()) return {};
    return fields[index];
}

bool Save(const std::vector<Favorite>& items) {
    if (g_directory.empty()) return false;
    std::filesystem::path path(g_directory);
    path /= L"ObjectLabel.favorites.csv";
    const bool ok = csv::Replace(path, [&](std::ostream& out) {
        out << "\xEF\xBB\xBFword,level,pos,phonetic,chinese,object\n";
        for (const Favorite& item : items) {
            out << csv::Quote(item.word) << ',' << csv::Quote(item.level) << ',' << csv::Quote(item.pos) << ','
                << csv::Quote(item.phonetic) << ',' << csv::Quote(item.chinese) << ',' << csv::Quote(item.object) << '\n';
        }
    });
    if (!ok) modlog::Write("could not write ObjectLabel.favorites.csv");
    return ok;
}

}  // namespace

int Load(const std::wstring& directory) {
    g_directory.clear();
    std::vector<Favorite> items;
    std::unordered_set<std::string> words;
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.favorites.csv";
    std::ifstream in(path);
    std::error_code ec;
    if (!in && (std::filesystem::exists(path, ec) || ec)) return -1;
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
        if (line.empty() || line == "word,level,pos,phonetic,chinese,object") continue;
        const std::vector<std::string> fields = csv::Row(line);
        Favorite item;
        item.word = Lower(Field(fields, 0));
        if (item.word.empty()) continue;
        item.level = Field(fields, 1);
        item.pos = Field(fields, 2);
        item.phonetic = Field(fields, 3);
        item.chinese = Field(fields, 4);
        item.object = Field(fields, 5);
        if (!words.insert(item.word).second) continue;
        items.push_back(std::move(item));
    }
    if (in.bad()) return -1;
    g_directory = directory;
    g_items.swap(items);
    g_words.swap(words);
    modlog::Write("favorites " + std::to_string(g_items.size()));
    return static_cast<int>(g_items.size());
}

bool Has(const std::string& word) { return g_words.find(Lower(word)) != g_words.end(); }

int Add(const Favorite& item) {
    if (item.word.empty() || Has(item.word)) return 0;
    return Change({item}, {}) ? 1 : -1;
}

bool Change(const std::vector<Favorite>& add, const std::vector<std::string>& remove) {
    if (add.empty() && remove.empty()) return true;
    auto items = g_items;
    auto words = g_words;
    items.erase(std::remove_if(items.begin(), items.end(), [&](const Favorite& item) {
        if (std::find(remove.begin(), remove.end(), item.word) == remove.end()) return false;
        words.erase(item.word);
        return true;
    }), items.end());
    for (Favorite item : add) {
        item.word = Lower(item.word);
        if (!item.word.empty() && words.insert(item.word).second) items.push_back(std::move(item));
    }
    if (!Save(items)) return false;
    g_items.swap(items);
    g_words.swap(words);
    return true;
}

int Count() { return static_cast<int>(g_items.size()); }

const std::vector<Favorite>& All() { return g_items; }

}  // namespace fav
