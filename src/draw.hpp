#pragma once

#include <string>

struct WorldLabel {
    float x = 0.0f;
    float y = 0.0f;
    float dist = 0.0f;
    float maxDist = 8.0f;
    int kind = 3;
    bool focused = false;
    bool known = false;
    std::string title;
    std::string detail;
};

namespace draw {

void World(const WorldLabel& label);
void Status(const std::string& status, const std::string& help, const std::string& notice);
void Corner(const std::string& text);

}  // namespace draw
