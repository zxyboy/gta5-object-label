#pragma once

#include "fav.hpp"

#include <string>
#include <vector>

namespace review {

struct Item {
    std::string word;
    int streak = 0;
    int due = 0;
    int last = 0;
    bool mastered = false;
};

// A correction replays the original attempt, never a second answer to the same word.
struct Attempt {
    int day = 0;
    std::vector<Item> before;
    std::vector<Favorite> missing;
    bool counted = false;
};

bool Load(const std::wstring& directory);
bool RememberNew(const std::string& word);
std::vector<std::string> DueWords(int today);
bool Grade(Attempt& attempt, const std::vector<Favorite>& targets, bool correct);
int Today();

}  // namespace review
