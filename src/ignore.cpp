#include "ignore.hpp"

#include "csv.hpp"
#include "log.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_set>

namespace ignore {
namespace {

std::unordered_set<std::string> g_words;
std::wstring g_directory;
int g_revision = 0;

std::string Trim(std::string text) {
    size_t begin = 0;
    while (begin < text.size() && (text[begin] == ' ' || text[begin] == '\t')) ++begin;
    size_t end = text.size();
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) --end;
    return text.substr(begin, end - begin);
}

// Only the whole looked-up name counts. "table" does not hide "Patio Lounger Table".
// Hyphen and space are the same, so Chain-Link Gate matches chain link gate.
std::string Key(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    bool space = false;
    for (unsigned char c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + 32);
        if (c == '-' || c == ' ' || c == '\t') {
            if (!out.empty()) space = true;
            continue;
        }
        if (space) {
            out.push_back(' ');
            space = false;
        }
        out.push_back(static_cast<char>(c));
    }
    return out;
}

std::filesystem::path FilePath() {
    std::filesystem::path path(g_directory);
    path /= L"ObjectLabel.ignore.txt";
    return path;
}

bool SaveKept(const std::unordered_set<std::string>& drop) {
    const std::filesystem::path path = FilePath();
    std::vector<std::string> lines;
    {
        std::ifstream in(path);
        std::string line;
        bool first = true;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (first) {
                first = false;
                if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF) {
                    line.erase(0, 3);
                }
            }
            const std::string trimmed = Trim(line);
            if (!trimmed.empty() && trimmed[0] != '#' && drop.find(Key(trimmed)) != drop.end()) continue;
            lines.push_back(line);
        }
        if (in.bad()) return false;
    }
    return csv::Replace(path, [&](std::ostream& out) {
        for (const std::string& line : lines) out << line << '\n';
    });
}

}  // namespace

int Load(const std::wstring& directory) {
    g_directory = directory;
    g_words.clear();
    ++g_revision;
    std::ifstream in(FilePath());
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
        line = Trim(line);
        if (line.empty() || line[0] == '#') continue;
        const std::string key = Key(line);
        if (!key.empty()) g_words.insert(key);
    }
    modlog::Write("ignored words " + std::to_string(g_words.size()));
    return static_cast<int>(g_words.size());
}

bool Hides(const std::string& title) {
    if (g_words.empty() || title.empty()) return false;
    return g_words.find(Key(title)) != g_words.end();
}

int Add(const std::string& word) {
    const std::string stored = Key(word);
    if (stored.empty() || g_directory.empty()) return 0;
    if (!g_words.insert(stored).second) return 0;
    const std::filesystem::path path = FilePath();
    const bool fresh = !std::filesystem::exists(path);
    std::ofstream out(path, std::ios::binary | std::ios::app);
    if (!out) {
        g_words.erase(stored);
        modlog::Write("could not write ObjectLabel.ignore.txt");
        return -1;
    }
    if (fresh) {
        out << "# One word or name per line. These are not drawn on screen.\n";
        out << "# While looking up a name, Delete adds that whole name here.\n";
        out << "# Edit this file by hand, then press F11.\n";
    }
    out << stored << "\n";
    ++g_revision;
    return 1;
}

int Remove(const std::string& title) {
    if (g_directory.empty() || title.empty() || !Hides(title)) return 0;
    const std::string key = Key(title);
    if (key.empty() || g_words.find(key) == g_words.end()) return 0;
    std::unordered_set<std::string> drop;
    drop.insert(key);
    if (!SaveKept(drop)) {
        modlog::Write("could not write ObjectLabel.ignore.txt");
        return -1;
    }
    for (const std::string& entry : drop) g_words.erase(entry);
    ++g_revision;
    return 1;
}

int Count() { return static_cast<int>(g_words.size()); }

int Revision() { return g_revision; }

}  // namespace ignore
