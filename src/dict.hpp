#pragma once

#include <memory>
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

struct Table;

// Build reads the files and touches no shared state, so it may run on any thread.
// Install and the lookups below must stay on the script thread.
std::shared_ptr<const Table> Build(const std::wstring& directory);
void Install(std::shared_ptr<const Table> table);
std::shared_ptr<const Table> Current();
int Size(const Table& table);

int Load(const std::wstring& directory);
bool HasLevels();
Gloss Lookup(const std::string& word);
// Whole object name from ObjectLabel.items.txt. Hyphen and space match.
Gloss LookupItem(const std::string& word);

bool HasLevels(const Table& table);
Gloss Lookup(const Table& table, const std::string& word);
Gloss LookupItem(const Table& table, const std::string& word);

}  // namespace dict
