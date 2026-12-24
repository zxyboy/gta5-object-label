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
    bool highlight = false;
    std::string title;
    std::string detail;
};

namespace draw {

// Within 360 rectangles: one background and at least two strips per label,
// plus up to 28 strips for the highlighted pointer.
constexpr int kWorldCapacity = (360 - 28) / 3;

void BeginWorld(int labelCount);
void World(const WorldLabel& label);
void Status(const std::string& status, const std::string& help, const std::string& notice);
void Corner(const std::string& text);

}  // namespace draw
