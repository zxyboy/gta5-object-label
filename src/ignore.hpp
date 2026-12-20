#pragma once

#include <string>

namespace ignore {

int Load(const std::wstring& directory);
bool Hides(const std::string& title);
int Add(const std::string& word);
int Count();
int Revision();

}  // namespace ignore
