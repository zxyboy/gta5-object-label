#pragma once

#include <string>

namespace garage {

void Load(const std::wstring& directory);
void Tick(int player);
std::string Notice();
void RequestSave();
void RequestCall(int kind);
void Clear();

}  // namespace garage
