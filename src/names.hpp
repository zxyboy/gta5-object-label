#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "dict.hpp"

struct ObjectName {
    bool known = false;
    bool skip = false;
    std::string title;
    std::string model;
};

struct PlaceMark {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    const char* title = nullptr;
};

namespace names {

struct Table;

unsigned int Hash(std::string_view text);

// PrepareRules must run once on the script thread before the first Build.
// Build may then run on any thread; Install and Resolve stay on the script thread.
void PrepareRules();
std::shared_ptr<const Table> Build(const std::wstring& directory, std::shared_ptr<const dict::Table> words);
void Install(std::shared_ptr<const Table> table);
std::shared_ptr<const Table> Current();
int Size(const Table& table);

int Load(const std::wstring& directory);
ObjectName Resolve(unsigned int hash);
ObjectName Nearby(float x, float y, float z);
const char* Fact(unsigned int hash);
const char* Zone(float x, float y, float z);
const char* PlaceNear(float x, float y, float z, float radius);
const char* Station(float x, float y, float z, float radius);
int CollectPlaces(float x, float y, float z, float radius, PlaceMark* out, int cap);
// Public services and shops for the pause map.
int CollectMapPlaces(PlaceMark* out, int cap);

}  // namespace names
