#include "dict.hpp"

#include "log.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace dict {

struct Row {
    std::string pos;
    std::string phonetic;
    std::string chinese;
};

struct Level {
    std::string pos;
    std::string level;
};

struct Table {
    std::unordered_map<std::string, Row> rows;
    std::unordered_map<std::string, std::vector<Level>> levels;
    bool hasLevels = false;
};

namespace {

std::shared_ptr<const Table> g_table = std::make_shared<Table>();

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

void StripBom(std::string& line) {
    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

int Rank(const std::string& level) {
    if (level == "A1") return 1;
    if (level == "A2") return 2;
    if (level == "B1") return 3;
    if (level == "B2") return 4;
    if (level == "C1") return 5;
    if (level == "C2") return 6;
    return 99;
}

std::string BestLevel(const Table& table, const std::string& word, const std::string& pos) {
    const auto it = table.levels.find(word);
    if (it == table.levels.end()) return {};
    std::string matched;
    std::string any;
    int matchedRank = 99;
    int anyRank = 99;
    for (const Level& row : it->second) {
        const int rank = Rank(row.level);
        if (rank < anyRank) {
            anyRank = rank;
            any = row.level;
        }
        if (!pos.empty() && row.pos == pos && rank < matchedRank) {
            matchedRank = rank;
            matched = row.level;
        }
    }
    if (!matched.empty()) return matched;
    return any;
}

void LoadLevels(const std::wstring& directory, Table& table) {
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.levels.txt";
    std::ifstream in(path);
    if (!in) {
        modlog::Write("no ObjectLabel.levels.txt");
        return;
    }
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) {
            first = false;
            StripBom(line);
        }
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        size_t at = 0;
        const std::string word = Lower(Field(line, at));
        Level row;
        row.pos = Field(line, at);
        row.level = Field(line, at);
        if (word.empty() || Rank(row.level) > 6) continue;
        table.levels[word].push_back(std::move(row));
    }
    modlog::Write("word levels " + std::to_string(table.levels.size()));
}

}  // namespace

std::shared_ptr<const Table> Build(const std::wstring& directory) {
    auto table = std::make_shared<Table>();
    LoadLevels(directory, *table);
    table->hasLevels = !table->levels.empty();
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.dict.txt";
    std::ifstream in(path);
    if (!in) {
        modlog::Write("no ObjectLabel.dict.txt");
        return table;
    }
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) {
            first = false;
            StripBom(line);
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
        table->rows.emplace(std::move(word), std::move(row));
    }
    modlog::Write("dictionary entries " + std::to_string(table->rows.size()));
    return table;
}

void Install(std::shared_ptr<const Table> table) {
    if (table) g_table = std::move(table);
}

std::shared_ptr<const Table> Current() { return g_table; }

int Size(const Table& table) { return static_cast<int>(table.rows.size()); }

int Load(const std::wstring& directory) {
    auto table = Build(directory);
    const int size = Size(*table);
    Install(std::move(table));
    return size;
}

bool HasLevels(const Table& table) { return table.hasLevels; }

bool HasLevels() { return HasLevels(*g_table); }

Gloss Lookup(const Table& table, const std::string& word) {
    Gloss gloss;
    gloss.word = Lower(word);
    const auto it = table.rows.find(gloss.word);
    if (it != table.rows.end()) {
        gloss.found = true;
        gloss.pos = it->second.pos;
        gloss.phonetic = it->second.phonetic;
        gloss.chinese = it->second.chinese;
    }
    gloss.level = BestLevel(table, gloss.word, gloss.pos);
    return gloss;
}

Gloss Lookup(const std::string& word) { return Lookup(*g_table, word); }

}  // namespace dict
