#pragma once

#include <cstdint>
#include <string>

struct ObjectName {
    bool known = false;
    bool skip = false;
    std::string title;
    std::string model;
};

namespace names {

int Load(const std::wstring& directory);
ObjectName Resolve(unsigned int hash);

}  // namespace names
