#pragma once

#include <string>

struct Settings {
    bool enabled = true;
    float distance = 40.0f;
    // 0 means -/= and distance= have no ceiling.
    float maxDistance = 0.0f;
    int maxLabels = 20;
    // 0 means [/] and max_labels= have no ceiling.
    int maxLabelsLimit = 0;
    // Building, shop, and factory names. Separate from the prop distance.
    float placeDistance = 60.0f;
    int maxPlaces = 6;
    // Public services and shops on the pause map. Off until F3 turns them on.
    bool mapBlips = false;
    // 0 props, 1 props and vehicles, 2 everything, 3 vehicles only, 4 pickups only
    int filter = 0;
    bool showModelId = false;
    bool showDistance = true;
    bool showUnknown = true;
    // Hide anything a wall, terrain, or closed door stands between it and the camera.
    bool lineOfSight = true;
    // Insert toggles the help panel without moving the status line.
    bool showHelp = false;
    // How long the word card stays open. 0 stays until F5.
    int wordSeconds = 30;
    // Ignored names still draw the box and distance, without the word.
    bool ignoreShowBox = true;
    // RGB for names listed in ObjectLabel.highlight.txt.
    int highlightR = 80;
    int highlightG = 220;
    int highlightB = 255;
    // auto, parakeet, sensevoice, qwen3, whisper, deepgram, or windows. Empty and unknown values mean auto.
    std::string asr = "auto";
};

namespace config {

Settings& Get();
void Load(const std::wstring& directory);
void Save();
const std::wstring& Directory();

}  // namespace config
