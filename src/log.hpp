#pragma once

#include <string>

namespace modlog {

void Open(const std::wstring& directory);
void Write(const std::string& line);

}  // namespace modlog
