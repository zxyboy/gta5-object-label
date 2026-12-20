#pragma once

#include <string>
#include <vector>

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
// Batched changes for one question, including undoing its automatic additions.
bool Change(const std::vector<Favorite>& add, const std::vector<std::string>& remove);
int Count();
const std::vector<Favorite>& All();

}  // namespace fav
