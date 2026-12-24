#pragma once

#include <string>

namespace highlight {

int Load(const std::wstring& directory);
bool Has(const std::string& title);
int Add(const std::string& title);
int Remove(const std::string& title);
int Count();
int Revision();

}  // namespace highlight
