#pragma once

#include <string>

namespace logf {

void Open(const std::wstring& directory);
void Write(const std::string& line);

}  // namespace logf
