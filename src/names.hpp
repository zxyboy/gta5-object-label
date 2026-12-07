#pragma once

#include <cstdint>
#include <string>
#include <string_view>

struct ObjectName {
    bool known = false;
    bool skip = false;
    std::string title;
    std::string model;
};

namespace names {

unsigned int Hash(std::string_view text);
int Load(const std::wstring& directory);
ObjectName Resolve(unsigned int hash);
ObjectName Nearby(float x, float y, float z);

}  // namespace names
