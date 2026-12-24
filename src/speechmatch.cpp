#include "speechmatch.hpp"

#include <cctype>
#include <string>
#include <vector>

namespace speechmatch {
namespace {

std::vector<std::string> Split(const std::string& text) {
    std::vector<std::string> words;
    std::string word;
    for (unsigned char c : text) {
        if (std::isalnum(c) || c == '\'') {
            word.push_back(static_cast<char>(std::tolower(c)));
        } else if (!word.empty()) {
            words.push_back(word);
            word.clear();
        }
    }
    if (!word.empty()) words.push_back(word);
    return words;
}

std::string Join(const std::vector<std::string>& words) {
    std::string out;
    for (const auto& word : words) {
        if (!out.empty()) out.push_back(' ');
        out += word;
    }
    return out;
}

bool Article(const std::string& word) {
    return word == "a" || word == "an" || word == "the";
}

std::string Stem(const std::string& word) {
    if (word.size() > 4 && word.compare(word.size() - 3, 3, "ies") == 0)
        return word.substr(0, word.size() - 3) + "y";
    if (word.size() > 4) {
        const auto tail = word.substr(word.size() - 2);
        if (tail == "es" && (word.compare(word.size() - 3, 1, "s") == 0 ||
                             word.compare(word.size() - 3, 1, "x") == 0 ||
                             word.compare(word.size() - 3, 1, "z") == 0 ||
                             word.compare(word.size() - 4, 2, "ch") == 0 ||
                             word.compare(word.size() - 4, 2, "sh") == 0))
            return word.substr(0, word.size() - 2);
    }
    if (word.size() > 3 && word.back() == 's' && word[word.size() - 2] != 's')
        return word.substr(0, word.size() - 1);
    return word;
}

bool ContainsPhrase(const std::vector<std::string>& heard, const std::vector<std::string>& target) {
    if (target.empty() || heard.size() < target.size()) return false;
    for (size_t i = 0; i + target.size() <= heard.size(); ++i) {
        bool same = true;
        for (size_t j = 0; j < target.size(); ++j) {
            if (heard[i + j] != target[j]) {
                same = false;
                break;
            }
        }
        if (same) return true;
    }
    return false;
}

}  // namespace

std::string Normalize(const std::string& text) {
    return Join(Split(text));
}

std::string Relax(const std::string& text) {
    auto words = Split(text);
    if (words.size() >= 2) {
        bool letters = true;
        for (const auto& word : words) {
            if (word.size() != 1 || !std::isalpha(static_cast<unsigned char>(word[0]))) {
                letters = false;
                break;
            }
        }
        if (letters) {
            std::string joined;
            for (const auto& word : words) joined += word;
            words = {joined};
        }
    }
    while (!words.empty() && Article(words.front())) words.erase(words.begin());
    while (!words.empty() && Article(words.back())) words.pop_back();
    for (auto& word : words) word = Stem(word);
    return Join(words);
}

bool Equivalent(const std::string& heard, const std::string& target) {
    const std::string left = Relax(heard);
    const std::string right = Relax(target);
    if (left.empty() || right.empty()) return false;
    if (left == right) return true;
    return ContainsPhrase(Split(left), Split(right));
}

std::string Snap(const std::string& heard, const std::vector<std::string>& lexicon) {
    const std::string relaxed = Relax(heard);
    if (relaxed.empty()) return {};
    std::string exact;
    int exactCount = 0;
    std::string contained;
    int containedCount = 0;
    for (const auto& item : lexicon) {
        const std::string name = Relax(item);
        if (name.empty()) continue;
        if (name == relaxed) {
            if (exact != item) {
                exact = item;
                ++exactCount;
            }
            continue;
        }
        // Only snap when the heard text contains the catalog name, not the reverse.
        if (ContainsPhrase(Split(relaxed), Split(name))) {
            if (contained != item) {
                contained = item;
                ++containedCount;
            }
        }
    }
    if (exactCount == 1) return exact;
    if (exactCount == 0 && containedCount == 1) return contained;
    return {};
}

bool Accept(const std::string& heard, const std::string& target,
            const std::vector<std::string>& lexicon) {
    if (Equivalent(heard, target)) return true;
    std::vector<std::string> names = lexicon;
    names.push_back(target);
    const std::string snapped = Snap(heard, names);
    return !snapped.empty() && Equivalent(snapped, target);
}

}  // namespace speechmatch
