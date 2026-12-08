#include "script.hpp"

#include "config.hpp"
#include "draw.hpp"
#include "fav.hpp"
#include "gap.hpp"
#include "gloss.hpp"
#include "log.hpp"
#include "module.hpp"
#include "dict.hpp"
#include "names.hpp"
#include "natives.hpp"
#include "reload.hpp"
#include "shv.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

std::atomic<int> g_toggle{0};
std::atomic<int> g_filter{0};
std::atomic<int> g_model{0};
std::atomic<int> g_unknown{0};
std::atomic<int> g_sightToggle{0};

struct HoldKey {
    int vk;
    bool down = false;
    ULONGLONG next = 0;
};

int HeldStep(HoldKey& key) {
    const bool down = (GetAsyncKeyState(key.vk) & 0x8000) != 0;
    const ULONGLONG now = GetTickCount64();
    int step = 0;
    if (down && !key.down) {
        step = 1;
        key.next = now + 350;
    } else if (down && now >= key.next) {
        step = 1;
        key.next = now + 70;
    }
    key.down = down;
    return step;
}

HoldKey g_keyMinus{VK_OEM_MINUS};
HoldKey g_keyNumMinus{VK_SUBTRACT};
HoldKey g_keyPlus{VK_OEM_PLUS};
HoldKey g_keyNumPlus{VK_ADD};
HoldKey g_keyCountDown{VK_OEM_4};
HoldKey g_keyCountUp{VK_OEM_6};
HoldKey g_keyLookup{'E'};
HoldKey g_keyLookupMouse{VK_XBUTTON1};
HoldKey g_keyFavorite{VK_F6};
HoldKey g_keyClose{VK_F5};

std::string g_focusTitle;

bool Pressed(HoldKey& key) {
    const bool down = (GetAsyncKeyState(key.vk) & 0x8000) != 0;
    const bool edge = down && !key.down;
    key.down = down;
    return edge;
}

ULONGLONG g_boot = 0;
ULONGLONG g_hint = 0;
ULONGLONG g_savedAt = 0;
bool g_dirty = false;

int g_lastPed = 0;

int g_objects[4096];
int g_vehicles[512];
int g_peds[512];
int g_pickups[256];

struct Sight {
    bool clear;
    ULONGLONG at;
};

// Probe results are reused for a few frames so a crowded room costs a handful of rays per frame.
std::unordered_map<int, Sight> g_sight;
ScrVec g_cam{};
int g_probesLeft = 0;
ULONGLONG g_sightPrunedAt = 0;
constexpr int kProbesPerFrame = 20;
constexpr ULONGLONG kSightFresh = 250;

struct Cand {
    float x;
    float y;
    float dist;
    float screen;
    int kind;
    bool known;
    bool place = false;
    std::string title;
    std::string model;
    std::string note;
    float wx = 0.0f;
    float wy = 0.0f;
    float wz = 0.0f;
};

bool SameText(const char* a, const char* b) {
    if (!a || !b) return false;
    while (*a && *b) {
        unsigned char ca = static_cast<unsigned char>(*a++);
        unsigned char cb = static_cast<unsigned char>(*b++);
        if (ca >= 'A' && ca <= 'Z') ca = static_cast<unsigned char>(ca + 32);
        if (cb >= 'A' && cb <= 'Z') cb = static_cast<unsigned char>(cb + 32);
        if (ca != cb) return false;
    }
    return *a == 0 && *b == 0;
}

bool AsciiText(const char* text) {
    if (!text || !*text) return false;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text); *p; ++p) {
        if (*p < 32 || *p > 126) return false;
    }
    return true;
}

std::string TitleKey(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    bool cap = true;
    for (char& c : text) {
        if (c == ' ' || c == '_' || c == '-') {
            cap = true;
            continue;
        }
        if (cap && c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
        cap = false;
    }
    return text;
}

void FillVehicle(unsigned int model, ObjectName& name) {
    const char* keyPtr = nat::VehicleLabelKey(model);
    if (!AsciiText(keyPtr)) return;
    const std::string key = keyPtr;
    if (SameText(key.c_str(), "NULL") || SameText(key.c_str(), "CARNOTFOUND")) return;

    const char* localPtr = nat::LabelText(key.c_str());
    if (AsciiText(localPtr) && !SameText(localPtr, "NULL") && !SameText(localPtr, key.c_str())) {
        name.title = localPtr;
    } else {
        name.title = TitleKey(key);
    }
    name.model = key;
    for (char& c : name.model) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    name.known = !name.title.empty();
}

bool Want(int filter, int kind) {
    switch (filter) {
        case 1: return kind == 3 || kind == 2 || kind == 4;
        case 2: return kind == 1 || kind == 2 || kind == 3 || kind == 4;
        case 3: return kind == 2;
        default: return kind == 3 || kind == 4;
    }
}

const char* FilterName(int filter) {
    switch (filter) {
        case 1: return "Props + Vehicles";
        case 2: return "Everything";
        case 3: return "Vehicles";
        default: return "Props";
    }
}

std::string Meters(float meters) {
    char buf[32];
    if (std::fabs(meters - std::round(meters)) < 0.05f) {
        std::snprintf(buf, sizeof(buf), "%.0f m", meters);
    } else {
        std::snprintf(buf, sizeof(buf), "%.1f m", meters);
    }
    return buf;
}

void ClearInput() {
    g_toggle.store(0);
    g_filter.store(0);
    g_model.store(0);
    g_unknown.store(0);
    g_sightToggle.store(0);
}

void ApplyInput() {
    Settings& cfg = config::Get();
    bool changed = false;
    if (g_toggle.exchange(0)) {
        cfg.enabled = !cfg.enabled;
        changed = true;
        g_hint = GetTickCount64();
    }
    if (g_filter.exchange(0)) {
        cfg.filter = (cfg.filter + 1) % 4;
        changed = true;
        g_hint = GetTickCount64();
    }
    if (g_model.exchange(0)) {
        cfg.showModelId = !cfg.showModelId;
        changed = true;
        g_hint = GetTickCount64();
    }
    if (g_unknown.exchange(0)) {
        cfg.showUnknown = !cfg.showUnknown;
        changed = true;
        g_hint = GetTickCount64();
    }
    if (g_sightToggle.exchange(0)) {
        cfg.lineOfSight = !cfg.lineOfSight;
        g_sight.clear();
        changed = true;
        g_hint = GetTickCount64();
    }
    const int distanceDelta = HeldStep(g_keyPlus) + HeldStep(g_keyNumPlus) - HeldStep(g_keyMinus) -
                              HeldStep(g_keyNumMinus);
    if (distanceDelta != 0) {
        cfg.distance += static_cast<float>(distanceDelta);
        if (cfg.distance < 1.0f) cfg.distance = 1.0f;
        if (cfg.distance > 40.0f) cfg.distance = 40.0f;
        changed = true;
        g_hint = GetTickCount64();
    }
    // Control 20 is INPUT_MULTIPLAYER_INFO: Xbox View/Back, PlayStation Share or the touchpad.
    // The same control is Z on a keyboard, so only honor it while a pad is the active input.
    const bool padLookup = !nat::UsingKeyboard(0) && nat::ControlJustPressed(0, 20);
    if ((Pressed(g_keyLookup) || Pressed(g_keyLookupMouse) || padLookup) && !g_focusTitle.empty()) {
        if (!gloss::Visible() || gloss::Title() != g_focusTitle) gloss::Show(g_focusTitle);
        else gloss::ResetTimer();
    }
    const bool padClose = gloss::Visible() && !nat::UsingKeyboard(0) &&
                          (nat::ControlJustPressed(0, 189) || nat::DisabledControlJustPressed(0, 189));
    if (Pressed(g_keyClose) || padClose) gloss::Hide();
    // D-pad right is control 190. It is usually disabled during play, so read both states.
    const bool padFavorite = gloss::Visible() && !nat::UsingKeyboard(0) &&
                             (nat::ControlJustPressed(0, 190) || nat::DisabledControlJustPressed(0, 190));
    if (gloss::Visible() && (Pressed(g_keyFavorite) || padFavorite)) gloss::Favorite();
    const int countDelta = HeldStep(g_keyCountUp) - HeldStep(g_keyCountDown);
    if (countDelta != 0) {
        cfg.maxLabels += countDelta;
        if (cfg.maxLabels < 1) cfg.maxLabels = 1;
        if (cfg.maxLabels > 30) cfg.maxLabels = 30;
        changed = true;
        g_hint = GetTickCount64();
    }
    if (changed) g_dirty = true;
    const ULONGLONG now = GetTickCount64();
    if (g_dirty && now - g_savedAt > 200) {
        config::Save();
        g_dirty = false;
        g_savedAt = now;
    }
}

std::string DetailOf(const Cand& cand, const Settings& cfg) {
    std::string detail = cand.note;
    if (cfg.showModelId && !cand.model.empty()) {
        if (!detail.empty()) detail += "   ";
        detail += cand.model;
    }
    if (cfg.showDistance) {
        if (!detail.empty()) detail += "   ";
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f m", cand.dist);
        detail += buf;
    }
    return detail;
}

bool Storefront(const std::string& title) {
    if (title == "Door" || title == "Garage Door" || title == "Shop") return true;
    if (title.size() >= 5 && title.compare(title.size() - 5, 5, " Door") == 0) {
        return title.find("Shop") != std::string::npos || title.find("Garage") != std::string::npos ||
               title.find("Store") != std::string::npos;
    }
    return false;
}

void AppendNote(std::string& note, const char* part, const std::string& title) {
    if (!part || !part[0]) return;
    if (SameText(part, title.c_str())) return;
    const size_t length = std::strlen(part);
    if (!note.empty()) {
        if (note.size() + 3 + length > 90) return;
        note += " / ";
    } else if (length > 90) {
        return;
    }
    note += part;
}

std::string NoteFor(unsigned int model, const ObjectName& name, float x, float y, float z) {
    std::string note;
    const char* fact = model == 0 ? nullptr : names::Fact(model);
    if (!fact && !name.model.empty()) fact = names::Fact(names::Hash(name.model));
    AppendNote(note, fact, name.title);
    if (name.title == "Radio" || name.title == "Boombox") {
        AppendNote(note, names::Station(x, y, z, 6.0f), name.title);
    }
    return note;
}

// A ray that stops close to the point it aimed at has reached the object: props sit on the
// floor, so the ground right under them is often what the ray touches first.
bool Reaches(const nat::ProbeHit& hit, int entity, float x, float y, float z, float slack) {
    if (!hit.hit || hit.entity == entity) return true;
    const float dx = hit.x - x;
    const float dy = hit.y - y;
    const float dz = hit.z - z;
    return dx * dx + dy * dy + dz * dz < slack * slack;
}

bool InSight(int entity, int player, const ScrVec& centre, const ScrVec& top, float slack) {
    const ULONGLONG now = GetTickCount64();
    const auto it = g_sight.find(entity);
    if (it != g_sight.end() && now - it->second.at < kSightFresh) return it->second.clear;
    if (g_probesLeft <= 0) return it != g_sight.end() && it->second.clear;
    --g_probesLeft;
    bool clear = Reaches(nat::Probe(g_cam.x, g_cam.y, g_cam.z, centre.x, centre.y, centre.z, player), entity,
                         centre.x, centre.y, centre.z, slack);
    if (!clear) {
        clear = Reaches(nat::Probe(g_cam.x, g_cam.y, g_cam.z, top.x, top.y, top.z, player), entity, top.x,
                        top.y, top.z, slack);
    }
    g_sight[entity] = Sight{clear, now};
    return clear;
}

void BeginSight() {
    g_cam = nat::CamCoord();
    g_probesLeft = kProbesPerFrame;
    const ULONGLONG now = GetTickCount64();
    if (now - g_sightPrunedAt < 2000) return;
    g_sightPrunedAt = now;
    for (auto it = g_sight.begin(); it != g_sight.end();) {
        if (now - it->second.at > 2000) it = g_sight.erase(it);
        else ++it;
    }
}

void Consider(int entity, int kind, int player, int vehicle, const Settings& cfg, float px, float py,
              float pz, std::unordered_set<int>& seen, std::vector<Cand>& out) {
    if (entity == 0 || entity == player || (vehicle != 0 && entity == vehicle)) return;
    if (!seen.insert(entity).second) return;
    if (!nat::Exists(entity)) return;

    const ScrVec pos = nat::Coords(entity);
    const float dx = pos.x - px;
    const float dy = pos.y - py;
    const float dz = pos.z - pz;
    const float dist2 = dx * dx + dy * dy + dz * dz;
    const float reach = cfg.distance + 20.0f;
    if (dist2 > reach * reach) return;
    if (!nat::Visible(entity) || nat::AttachedTo(entity, player)) return;
    if (kind == 1 && (nat::PedIsPlayer(entity) || nat::PedInVehicle(entity))) return;

    const unsigned int model = nat::Model(entity);
    ObjectName name = names::Resolve(model);
    if (name.skip) return;
    if (!name.known && kind == 2) FillVehicle(model, name);
    if (!name.known) {
        const ObjectName placed = names::Nearby(pos.x, pos.y, pos.z);
        if (placed.known && !placed.skip) name = placed;
    }
    if (Storefront(name.title)) {
        if (const char* place = names::PlaceNear(pos.x, pos.y, pos.z, 15.0f)) {
            name.title = place;
            name.known = true;
        }
    }
    if (!name.known && !cfg.showUnknown) return;

    ScrVec minimum{};
    ScrVec maximum{};
    nat::ModelDimensions(model, &minimum, &maximum);
    const float height = std::fabs(maximum.z - minimum.z);
    const float width = std::max(std::fabs(maximum.x - minimum.x), std::fabs(maximum.y - minimum.y));
    const bool sized = std::isfinite(height) && std::isfinite(width) && height > 0.02f && height < 80.0f &&
                       width < 80.0f;
    if (sized && (height > 45.0f || width > 40.0f)) return;
    if (sized && !name.known && height < 0.28f && width < 0.28f) return;

    float gap = std::sqrt(dist2);
    if (sized) {
        const ScrVec local = nat::OffsetFromWorld(entity, px, py, pz);
        gap = SurfaceGap(local.x, local.y, local.z, minimum.x, minimum.y, minimum.z, maximum.x,
                          maximum.y, maximum.z);
    }
    if (gap < 0.08f) gap = 0.0f;
    if (gap > cfg.distance) return;

    float top = pos.z + 0.85f;
    if (sized) top = pos.z + std::max(minimum.z, maximum.z) + 0.12f;
    float sx = 0.0f;
    float sy = 0.0f;
    if (!nat::WorldToScreen(pos.x, pos.y, top, &sx, &sy)) return;
    if (sx < -0.02f || sx > 1.02f || sy < -0.02f || sy > 1.02f) return;

    if (cfg.lineOfSight) {
        ScrVec centre = pos;
        centre.z += 0.3f;
        float slack = 0.6f;
        if (sized) {
            centre = nat::OffsetInWorld(entity, (minimum.x + maximum.x) * 0.5f, (minimum.y + maximum.y) * 0.5f,
                                        (minimum.z + maximum.z) * 0.5f);
            slack = std::min(2.5f, std::max(0.6f, width * 0.5f));
        }
        ScrVec peak = pos;
        peak.z = top - 0.12f;
        if (!InSight(entity, player, centre, peak, slack)) return;
    }

    if (!name.known) {
        if (kind == 2) name.title = "Unknown vehicle";
        else if (kind == 1) name.title = "Unknown person";
        else name.title = "Unknown object";
    }
    if (name.model.empty()) {
        char hex[16];
        std::snprintf(hex, sizeof(hex), "0x%08X", model);
        name.model = hex;
    }

    Cand cand;
    cand.x = sx;
    cand.y = sy;
    cand.dist = gap;
    const float ox = sx - 0.5f;
    const float oy = sy - 0.5f;
    cand.screen = ox * ox + oy * oy;
    cand.kind = kind;
    cand.known = name.known;
    cand.place = false;
    cand.wx = pos.x;
    cand.wy = pos.y;
    cand.wz = pos.z;
    cand.note = NoteFor(model, name, pos.x, pos.y, pos.z);
    cand.title = std::move(name.title);
    cand.model = std::move(name.model);
    out.push_back(std::move(cand));
}

int PlaceKey(float x, float y, float z) {
    const int ix = static_cast<int>(std::floor(x * 2.0f));
    const int iy = static_cast<int>(std::floor(y * 2.0f));
    const int iz = static_cast<int>(std::floor(z * 2.0f));
    const unsigned int hash = static_cast<unsigned int>(ix) * 73856093u ^
                              static_cast<unsigned int>(iy) * 19349663u ^
                              static_cast<unsigned int>(iz) * 83492791u;
    int key = static_cast<int>(hash & 0x7fffffffu);
    if (key == 0) key = 1;
    return -key;
}

bool PlaceInSight(int key, int player, float x, float y, float z) {
    const ULONGLONG now = GetTickCount64();
    const auto it = g_sight.find(key);
    if (it != g_sight.end() && now - it->second.at < kSightFresh) return it->second.clear;
    if (g_probesLeft <= 0) return it != g_sight.end() && it->second.clear;
    --g_probesLeft;
    const float tx = x;
    const float ty = y;
    const float tz = z + 0.6f;
    const bool clear = Reaches(nat::Probe(g_cam.x, g_cam.y, g_cam.z, tx, ty, tz, player), 0, tx, ty, tz, 2.0f);
    g_sight[key] = Sight{clear, now};
    return clear;
}

void AddPlaces(int player, const Settings& cfg, float px, float py, float pz, std::vector<Cand>& out) {
    if (!Want(cfg.filter, 4)) return;
    PlaceMark marks[24];
    const int count = names::CollectPlaces(px, py, pz, cfg.distance, marks, 24);
    for (int i = 0; i < count; ++i) {
        const PlaceMark& mark = marks[i];
        if (!mark.title || !mark.title[0]) continue;
        const float dx = mark.x - px;
        const float dy = mark.y - py;
        const float dz = mark.z - pz;
        const float dist2 = dx * dx + dy * dy + dz * dz;
        const float gap = std::sqrt(dist2);
        if (gap > cfg.distance) continue;
        float sx = 0.0f;
        float sy = 0.0f;
        if (!nat::WorldToScreen(mark.x, mark.y, mark.z + 1.2f, &sx, &sy)) continue;
        if (sx < -0.02f || sx > 1.02f || sy < -0.02f || sy > 1.02f) continue;
        if (cfg.lineOfSight && !PlaceInSight(PlaceKey(mark.x, mark.y, mark.z), player, mark.x, mark.y, mark.z)) {
            continue;
        }
        Cand cand;
        cand.x = sx;
        cand.y = sy;
        cand.dist = gap;
        const float ox = sx - 0.5f;
        const float oy = sy - 0.5f;
        cand.screen = ox * ox + oy * oy;
        cand.kind = 4;
        cand.known = true;
        cand.place = true;
        cand.title = mark.title;
        cand.wx = mark.x;
        cand.wy = mark.y;
        cand.wz = mark.z;
        ObjectName name;
        name.title = cand.title;
        name.known = true;
        cand.note = NoteFor(0, name, mark.x, mark.y, mark.z);
        out.push_back(std::move(cand));
    }
}

void ScanPool(int* handles, int count, int kind, int player, int vehicle, const Settings& cfg, float px,
              float py, float pz, std::unordered_set<int>& seen, std::vector<Cand>& out) {
    if (!Want(cfg.filter, kind)) return;
    for (int i = 0; i < count; ++i) {
        Consider(handles[i], kind, player, vehicle, cfg, px, py, pz, seen, out);
    }
}

void DrawStatus(bool enabled) {
    const ULONGLONG now = GetTickCount64();
    const bool showKeys = (g_boot != 0 && now - g_boot < 7000) || (g_hint != 0 && now - g_hint < 7000);
    const std::string notice = reload::Notice();
    if (!enabled) {
        if (!notice.empty()) draw::Status(notice, "");
        else if (showKeys) draw::Status("F7    show English names on nearby objects", "");
        return;
    }
    const Settings& cfg = config::Get();
    std::string primary = "Labels   ";
    primary += FilterName(cfg.filter);
    primary += "   ";
    primary += Meters(cfg.distance);
    primary += "   show ";
    primary += std::to_string(cfg.maxLabels);
    if (!cfg.showUnknown) primary += "   named only";
    if (!cfg.lineOfSight) primary += "   through walls";
    const char* keys = "F3 walls  F7 hide  F8 filter  F9 model  F10 unk  F11 reload  -/= range  [/] count  E word  F6 save";
    if (!notice.empty()) draw::Status(primary, notice);
    else draw::Status(primary, showKeys ? keys : "");
}

int CurrentPlayerPed() {
    const int ped = nat::GetPlayerPed(nat::PlayerId());
    if (ped != 0) return ped;
    return nat::PlayerPedId();
}

void Tick() {
    if (nat::PlayerSwitchInProgress()) {
        ClearInput();
        g_focusTitle.clear();
        return;
    }
    const int player = CurrentPlayerPed();
    const bool control = player != 0 && nat::PlayerControlOn(nat::PlayerId());
    if ((nat::PauseMenu() || nat::Cutscene()) && !control) {
        ClearInput();
        g_focusTitle.clear();
        return;
    }
    ApplyInput();
    const Settings& cfg = config::Get();
    if (!cfg.enabled) {
        g_focusTitle.clear();
        DrawStatus(false);
        return;
    }

    if (player == 0) {
        g_focusTitle.clear();
        DrawStatus(true);
        return;
    }
    if (player != g_lastPed) {
        modlog::Write("player ped " + std::to_string(g_lastPed) + " -> " + std::to_string(player));
        g_lastPed = player;
    }

    const int vehicle = nat::VehiclePedIsIn(player);
    const ScrVec origin = nat::Coords(player);
    if (!std::isfinite(origin.x) || !std::isfinite(origin.y) || !std::isfinite(origin.z)) {
        g_focusTitle.clear();
        DrawStatus(true);
        return;
    }
    if (cfg.lineOfSight) BeginSight();
    std::vector<Cand> found;
    found.reserve(64);
    std::unordered_set<int> seen;
    seen.reserve(128);

    int objects = shv::WorldGetAllObjects(g_objects, 4096);
    int pickups = shv::WorldGetAllPickups(g_pickups, 256);
    int vehicles = shv::WorldGetAllVehicles(g_vehicles, 512);
    int peds = shv::WorldGetAllPeds(g_peds, 512);
    if (objects < 0) objects = 0;
    if (pickups < 0) pickups = 0;
    if (vehicles < 0) vehicles = 0;
    if (peds < 0) peds = 0;
    if (objects > 4096) objects = 4096;
    if (pickups > 256) pickups = 256;
    if (vehicles > 512) vehicles = 512;
    if (peds > 512) peds = 512;
    ScanPool(g_objects, objects, 3, player, vehicle, cfg, origin.x, origin.y, origin.z, seen, found);
    ScanPool(g_pickups, pickups, 3, player, vehicle, cfg, origin.x, origin.y, origin.z, seen, found);
    ScanPool(g_vehicles, vehicles, 2, player, vehicle, cfg, origin.x, origin.y, origin.z, seen, found);
    ScanPool(g_peds, peds, 1, player, vehicle, cfg, origin.x, origin.y, origin.z, seen, found);
    AddPlaces(player, cfg, origin.x, origin.y, origin.z, found);

    std::sort(found.begin(), found.end(), [](const Cand& a, const Cand& b) { return a.dist < b.dist; });
    if (found.size() > 40) found.resize(40);

    std::vector<Cand> shown;
    shown.reserve(static_cast<size_t>(cfg.maxLabels));
    for (const Cand& cand : found) {
        bool crowded = false;
        for (const Cand& other : shown) {
            const float dx = cand.x - other.x;
            const float dy = cand.y - other.y;
            if (dx * dx + dy * dy < 0.0016f) {
                crowded = true;
                break;
            }
        }
        if (!crowded && cand.place) {
            for (const Cand& other : shown) {
                if (other.title != cand.title) continue;
                const float dx = cand.wx - other.wx;
                const float dy = cand.wy - other.wy;
                const float dz = cand.wz - other.wz;
                if (dx * dx + dy * dy + dz * dz < 36.0f) {
                    crowded = true;
                    break;
                }
            }
        }
        if (crowded) continue;
        shown.push_back(cand);
        if (static_cast<int>(shown.size()) >= cfg.maxLabels) break;
    }

    int focus = -1;
    float best = 0.05f;
    for (int i = 0; i < static_cast<int>(shown.size()); ++i) {
        if (shown[i].screen < best) {
            best = shown[i].screen;
            focus = i;
        }
    }

    for (int i = 0; i < static_cast<int>(shown.size()); ++i) {
        if (i == focus) continue;
        WorldLabel label;
        label.x = shown[i].x;
        label.y = shown[i].y;
        label.dist = shown[i].dist;
        label.maxDist = cfg.distance;
        label.kind = shown[i].kind;
        label.focused = false;
        label.known = shown[i].known;
        label.title = shown[i].title;
        label.detail = DetailOf(shown[i], cfg);
        draw::World(label);
    }
    if (focus >= 0) {
        WorldLabel label;
        label.x = shown[focus].x;
        label.y = shown[focus].y;
        label.dist = shown[focus].dist;
        label.maxDist = cfg.distance;
        label.kind = shown[focus].kind;
        label.focused = true;
        label.known = shown[focus].known;
        label.title = shown[focus].title;
        label.detail = DetailOf(shown[focus], cfg);
        draw::World(label);
    }
    g_focusTitle = focus >= 0 ? shown[focus].title : std::string();
    DrawStatus(true);
    const char* zone = names::Zone(origin.x, origin.y, origin.z);
    if (zone && zone[0]) draw::Corner(zone);
}

}  // namespace

void OnKeyboard(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt,
                BOOL wasDownBefore, BOOL isUpNow) {
    (void)repeats;
    (void)scanCode;
    (void)isExtended;
    (void)isWithAlt;
    const bool down = isUpNow == FALSE;
    const bool edge = down && wasDownBefore == FALSE;
    if (!edge) return;
    if (key == VK_F7) g_toggle.store(1);
    else if (key == VK_F8) g_filter.store(1);
    else if (key == VK_F9) g_model.store(1);
    else if (key == VK_F10) g_unknown.store(1);
    else if (key == VK_F11) reload::Request();
    else if (key == VK_F3) g_sightToggle.store(1);
}

void ScriptMain() {
    const std::wstring directory = ModuleDirectory();
    modlog::Open(directory);
    modlog::Write("ObjectLabel 1.0");
    if (shv::LastError()[0] != '\0' && std::strcmp(shv::LastError(), "ok") != 0) {
        modlog::Write(shv::LastError());
    }
    config::Load(directory);
    dict::Load(directory);
    fav::Load(directory);
    const int count = names::Load(directory);
    modlog::Write("ready, " + std::to_string(count) + " english names");
    reload::Start(directory);
    g_boot = GetTickCount64();
    g_hint = g_boot;
    while (true) {
        reload::Poll();
        Tick();
        shv::ScriptWait(0);
    }
}
