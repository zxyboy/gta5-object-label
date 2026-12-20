#include "ignore.hpp"

#include "log.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace ignore {
namespace {

std::unordered_set<std::string> g_words;
std::wstring g_directory;
int g_revision = 0;

std::string Lower(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    return text;
}

std::string Trim(std::string text) {
    size_t begin = 0;
    while (begin < text.size() && (text[begin] == ' ' || text[begin] == '\t')) ++begin;
    size_t end = text.size();
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) --end;
    return text.substr(begin, end - begin);
}

std::vector<std::string> Words(const std::string& title) {
    std::vector<std::string> words;
    std::string word;
    auto flush = [&]() {
        if (!word.empty()) words.push_back(word);
        word.clear();
    };
    for (unsigned char c : title) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '\'') word.push_back(static_cast<char>(c));
        else flush();
    }
    flush();
    return words;
}

std::filesystem::path FilePath() {
    std::filesystem::path path(g_directory);
    path /= L"ObjectLabel.ignore.txt";
    return path;
}

bool HasPhrase(const std::vector<std::string>& words, const std::string& phrase) {
    const std::vector<std::string> parts = Words(phrase);
    if (parts.empty() || parts.size() > words.size()) return false;
    for (size_t i = 0; i + parts.size() <= words.size(); ++i) {
        bool same = true;
        for (size_t j = 0; j < parts.size(); ++j) {
            if (words[i + j] != parts[j]) {
                same = false;
                break;
            }
        }
        if (same) return true;
    }
    return false;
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
        g_words.insert(Lower(line));
    }
    modlog::Write("ignored words " + std::to_string(g_words.size()));
    return static_cast<int>(g_words.size());
}

bool Hides(const std::string& title) {
    if (g_words.empty() || title.empty()) return false;
    const std::string lower = Lower(title);
    if (g_words.find(lower) != g_words.end()) return true;
    const std::vector<std::string> words = Words(lower);
    for (const std::string& word : words) {
        if (g_words.find(word) != g_words.end()) return true;
    }
    for (const std::string& entry : g_words) {
        if (entry.find(' ') != std::string::npos && HasPhrase(words, entry)) return true;
    }
    return false;
}

int Add(const std::string& word) {
    const std::string stored = Lower(Trim(word));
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
        out << "# While looking up a word, Delete adds the current words here.\n";
        out << "# Edit this file by hand, then press F11.\n";
    }
    out << stored << "\n";
    ++g_revision;
    return 1;
}

int Count() { return static_cast<int>(g_words.size()); }

int Revision() { return g_revision; }

}  // namespace ignore
