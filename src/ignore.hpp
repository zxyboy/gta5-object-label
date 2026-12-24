#pragma once

#include <string>

namespace ignore {

int Load(const std::wstring& directory);
bool Hides(const std::string& title);
int Add(const std::string& word);
// Drop this whole looked-up name from the ignore list.
int Remove(const std::string& title);
int Count();
int Revision();

}  // namespace ignore
