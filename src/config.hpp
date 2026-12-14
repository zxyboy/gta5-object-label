#pragma once

#include <string>

struct Settings {
    bool enabled = true;
    float distance = 8.0f;
    int maxLabels = 20;
    // Building, shop, and factory names. Separate from the prop distance.
    float placeDistance = 60.0f;
    int maxPlaces = 6;
    // Public services and shops on the pause map: hospital, police, fire,
    // 24/7, Ammu-Nation, barber, tattoo, clothes, gas, and Los Santos Customs.
    // The corner radar shows them only nearby.
    bool mapBlips = true;
    // 0 props, 1 props and vehicles, 2 everything, 3 vehicles only
    int filter = 0;
    bool showModelId = false;
    bool showDistance = true;
    bool showUnknown = true;
    // Hide anything a wall, terrain, or closed door stands between it and the camera.
    bool lineOfSight = true;
};

namespace config {

Settings& Get();
void Load(const std::wstring& directory);
void Save();
const std::wstring& Directory();

}  // namespace config
