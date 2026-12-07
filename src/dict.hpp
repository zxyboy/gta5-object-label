#pragma once

#include <string>

struct Gloss {
    bool found = false;
    std::string word;
    std::string pos;
    std::string phonetic;
    std::string level;
    std::string chinese;
};

namespace dict {

int Load(const std::wstring& directory);
Gloss Lookup(const std::string& word);

}  // namespace dict
