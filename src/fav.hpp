#pragma once

#include <string>

struct Favorite {
    std::string word;
    std::string level;
    std::string pos;
    std::string phonetic;
    std::string chinese;
    std::string object;
};

namespace fav {

int Load(const std::wstring& directory);
bool Has(const std::string& word);
int Add(const Favorite& item);
int Count();

}  // namespace fav
