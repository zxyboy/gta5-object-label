#include "script.hpp"

#include "config.hpp"
#include "draw.hpp"
#include "fav.hpp"
#include "highlight.hpp"
#include "ignore.hpp"
#include "garage.hpp"
#include "gap.hpp"
#include "gloss.hpp"
#include "listen.hpp"
#include "log.hpp"
#include "module.hpp"
#include "dict.hpp"
#include "names.hpp"
#include "practice.hpp"
#include "natives.hpp"
#include "reload.hpp"
#include "shv.hpp"
#include "speechmatch.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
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
std::atomic<int> g_mapToggle{0};
std::atomic<int> g_helpToggle{0};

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
HoldKey g_keyIgnore{VK_DELETE};
HoldKey g_keyHighlight{'H'};
HoldKey g_keyClose{VK_F5};
HoldKey g_keyRecall{VK_END};
HoldKey g_keyReview{VK_OEM_5};
HoldKey g_keySeek{VK_OEM_1};
bool g_backPending = false;
bool g_backDown = false;
bool g_rightDown = false;
bool g_downDown = false;
bool g_leftDown = false;
bool g_upDown = false;
bool g_talkHeld = false;

enum class Pronounce { Idle, Starting, Listening, Finishing };
Pronounce g_pronounce = Pronounce::Idle;
std::string g_pronounceTitle;
std::vector<std::string> g_lexicon;

std::string NormalizeSpeech(const std::string& text) {
    std::string out;
    bool space = false;
    for (unsigned char c : text) {
        if (std::isalnum(c) || c == '\'') {
            out.push_back(static_cast<char>(std::tolower(c)));
            space = false;
        } else if (!out.empty() && !space) {
            out.push_back(' ');
            space = true;
        }
    }
    if (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

void StopPronounce() {
    if (g_pronounce == Pronounce::Idle) return;
    speech::Cancel();
    g_pronounce = Pronounce::Idle;
    g_pronounceTitle.clear();
    if (!practice::Busy()) gloss::Hold(false);
}

void ShowPronounce(const std::string& footer) {
    gloss::Hold(true);
    gloss::SetFooter(footer);
}

void BeginPronounce() {
    if (!gloss::Visible() || gloss::Title().empty()) return;
    speech::Warmup();
    if (!speech::Begin()) {
        ShowPronounce("无法启动语音识别。");
        gloss::Hold(false);
        gloss::ResetTimer();
        return;
    }
    g_pronounce = Pronounce::Starting;
    g_pronounceTitle = gloss::Title();
    ShowPronounce("正在准备麦克风，请保持按住…\n" + speech::Engine());
}

void FinishPronounce() {
    if (g_pronounce != Pronounce::Starting && g_pronounce != Pronounce::Listening) return;
    speech::Finish();
    g_pronounce = Pronounce::Finishing;
    ShowPronounce("正在识别…\n" + speech::Engine());
}

void TickPronounce() {
    if (g_pronounce == Pronounce::Idle) return;
    if (!gloss::Visible() || gloss::Title() != g_pronounceTitle) {
        StopPronounce();
        return;
    }
    if (g_pronounce == Pronounce::Starting && speech::Ready()) {
        g_pronounce = Pronounce::Listening;
        ShowPronounce("正在听… 说完松开\n" + speech::Engine());
    }
    if (g_pronounce != Pronounce::Finishing && g_pronounce != Pronounce::Starting &&
        g_pronounce != Pronounce::Listening)
        return;
    speech::Result result;
    if (!speech::Take(result)) return;
    const std::string heard = NormalizeSpeech(result.text);
    std::string footer;
    if (heard.empty()) {
        footer = result.error.empty() ? "没有听清，请重试。" : result.error;
    } else if (speechmatch::Accept(result.text, g_pronounceTitle, g_lexicon)) {
        footer = "听到：" + result.text + "\n✓ 发音正确";
    } else {
        footer = "听到：" + result.text + "\n✗ 发音错误";
    }
    const bool graded = !heard.empty();
    const bool correct = graded && speechmatch::Accept(result.text, g_pronounceTitle, g_lexicon);
    const std::string answer = g_pronounceTitle;
    g_pronounce = Pronounce::Idle;
    g_pronounceTitle.clear();
    gloss::SetFooter(footer);
    gloss::Hold(false);
    gloss::ResetTimer();
    if (graded) gloss::CuePronounce(correct, answer);
}

std::string g_focusTitle;

bool Pressed(HoldKey& key) {
    const bool down = (GetAsyncKeyState(key.vk) & 0x8000) != 0;
    const bool edge = down && !key.down;
    key.down = down;
    return edge;
}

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
std::unordered_set<int> g_guidKeep;
ScrVec g_cam{};
int g_probesLeft = 0;
ULONGLONG g_sightPrunedAt = 0;
constexpr int kProbesPerFrame = 8;
constexpr int kSightInFlight = 16;
constexpr ULONGLONG kSightFresh = 250;

struct PendingSight {
    int handle = 0;
    int stage = 0;
    int ignore = 0;
    ScrVec centre{};
    ScrVec top{};
    float slack = 0.6f;
};

std::unordered_map<int, PendingSight> g_pendingSight;

struct Cand {
    float x;
    float y;
    float dist;
    float screen;
    int kind;
    bool known;
    bool place = false;
    bool hideWord = false;
    std::string title;
    std::string model;
    std::string note;
    float wx = 0.0f;
    float wy = 0.0f;
    float wz = 0.0f;
    int entity = 0;
    ScrVec sightCentre{};
    ScrVec sightTop{};
    float sightSlack = 0.6f;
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

bool Collectible(unsigned int modelHash, const std::string& model) {
    std::string name = model;
    for (char& c : name) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    if (name.size() >= 2 && name[0] == 'w' && name[1] == '_') return true;
    const char* known[] = {
        "prop_ld_health_pack", "prop_ld_armour",       "prop_bodyarmour_02",    "prop_bodyarmour_03",
        "prop_bodyarmour_04",  "prop_bodyarmour_05",   "prop_bodyarmour_06",    "prop_rad_waste_barrel_01",
        "prop_space_pistol",   "prop_space_rifle",     "prop_sub_chunk_01",     "prop_cs_pamphlet_01",
        "p_cs_pamphlet_01_s",  "prop_cs_documents_01", "prop_cs_rolled_paper",  "p_cs_papers_01",
        "p_cs_papers_02",      "p_cs_papers_03",       "hei_prop_heist_docs_01", "hei_prison_heist_docs",
        "p_secret_weapon_02",
    };
    for (const char* id : known) {
        if (name == id || names::Hash(id) == modelHash) return true;
    }
    return false;
}

bool Want(int filter, int kind) {
    switch (filter) {
        case 1: return kind == 3 || kind == 2 || kind == 4 || kind == 5;
        case 2: return kind == 1 || kind == 2 || kind == 3 || kind == 4 || kind == 5;
        case 3: return kind == 2;
        case 4: return kind == 5;
        default: return kind == 3 || kind == 4 || kind == 5;
    }
}

const char* FilterName(int filter) {
    switch (filter) {
        case 1: return "Props + Vehicles";
        case 2: return "Everything";
        case 3: return "Vehicles";
        case 4: return "Items";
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

void DrainSight();

void ClearInput() {
    g_toggle.store(0);
    g_filter.store(0);
    g_model.store(0);
    g_unknown.store(0);
    g_sightToggle.store(0);
    g_backPending = false;
    g_backDown = false;
    g_rightDown = false;
    g_downDown = false;
    g_leftDown = false;
    g_upDown = false;
    g_talkHeld = false;
    StopPronounce();
    garage::Clear();
}

void PracticeInput(int player, bool control) {
    const bool pad = !nat::UsingKeyboard(0);
    auto padHeld = [pad](int a, int b, int c) {
        return pad && (nat::Held(a) || nat::Held(b) || nat::Held(c));
    };
    auto padTap = [pad](int a, int b, int c, bool& held) {
        const bool downNow = pad && (nat::Held(a) || nat::Held(b) || nat::Held(c));
        const bool edge = downNow && !held;
        held = downNow;
        auto pressed = [pad](int id) {
            return pad && (nat::ControlJustPressed(0, id) || nat::DisabledControlJustPressed(0, id));
        };
        return edge || pressed(a) || pressed(b) || pressed(c);
    };
    // Control 20 is D-pad down on a controller, not the View/Back button.
    const bool back = padHeld(244, 217, 236);
    const bool backTap = padTap(244, 217, 236, g_backDown);
    const bool right = padTap(235, 190, 175, g_rightDown);
    const bool down = padTap(233, 187, 173, g_downDown);
    const bool up = padTap(232, 188, 172, g_upDown);
    const bool left = padTap(234, 189, 174, g_leftDown);
    const bool review = Pressed(g_keyReview) || (back && right);
    const bool seek = Pressed(g_keySeek) || (back && down);
    const bool cardOpen = gloss::Visible() && !practice::Busy();
    const bool recall = Pressed(g_keyRecall) || (up && !cardOpen);
    const bool mark = Pressed(g_keyHighlight) || (up && cardOpen);
    // Back is also the modifier for starting a session. A chord must not submit an answer.
    if (backTap) g_backPending = true;
    if (!pad || review || seek || recall) g_backPending = false;
    const bool padBackLookup = g_backPending && !back;
    if (!back) g_backPending = false;
    const bool padRightLookup = right && !back &&
        (!practice::Busy() ? (!gloss::Visible() || gloss::Title() != g_focusTitle)
                           : practice::RightConfirms());
    const bool keyboardLookup = Pressed(g_keyLookup);
    const bool lookup = Pressed(g_keyLookupMouse) || keyboardLookup || padBackLookup || padRightLookup;
    const bool close = Pressed(g_keyClose) || left;
    const bool yes = Pressed(g_keyFavorite) || (right && !back && !padRightLookup);
    const bool no = Pressed(g_keyIgnore) || (down && !back);
    const bool talk = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0 || (pad && nat::Held(44));
    const bool talkStart = talk && !g_talkHeld;
    const bool talkEnd = !talk && g_talkHeld;
    g_talkHeld = talk;

    const bool toggle = review || seek || recall;
    const bool active = practice::Busy();
    if (active || toggle) {
        if (!config::Get().enabled || !player || !control || nat::PedInVehicle(player) ||
            nat::Wanted() || nat::OnMission()) {
            if (active) practice::Stop();
            g_backPending = false;
            return;
        }
        // Controller shortcuts stay readable, and the same buttons still do their game actions.
        if (!pad) {
            if (!practice::Seeking()) nat::Disable(22);  // Space / jump
            nat::Disable(38);  // pickup
            nat::Disable(46);  // talk
            nat::Disable(51);  // E / context
        }
        if (close) {
            practice::Stop();
            g_backPending = false;
        } else if (toggle) {
            practice::Toggle(review ? practice::Mode::Review : seek ? practice::Mode::Seek : practice::Mode::Recall);
        } else if (lookup) practice::Handle(practice::Action::Confirm, g_focusTitle);
        else if (talkEnd) practice::Handle(practice::Action::Release, g_focusTitle);
        else if (talkStart) practice::Handle(practice::Action::Talk, g_focusTitle);
        else if (yes) practice::Handle(practice::Action::Correct, g_focusTitle);
        else if (no) practice::Handle(practice::Action::Wrong, g_focusTitle);
        return;
    }
    if (gloss::Visible() && !pad) nat::Disable(22);  // Space checks pronunciation, not jump.
    if (lookup && !g_focusTitle.empty()) {
        StopPronounce();
        if (!gloss::Visible() || gloss::Title() != g_focusTitle) gloss::Show(g_focusTitle);
        else gloss::ResetTimer();
    }
    if (close) {
        StopPronounce();
        gloss::Hide();
    } else if (yes && gloss::Visible()) {
        StopPronounce();
        gloss::Favorite();
    } else if (no && gloss::Visible()) {
        StopPronounce();
        gloss::Ignore();
    } else if (mark && gloss::Visible()) {
        StopPronounce();
        gloss::Highlight();
    } else if (talkEnd) FinishPronounce();
    else if (talkStart && gloss::Visible()) BeginPronounce();
}

void ApplyInput(int player, bool control) {
    Settings& cfg = config::Get();
    bool changed = false;
    if (g_toggle.exchange(0)) {
        cfg.enabled = !cfg.enabled;
        changed = true;
    }
    if (g_filter.exchange(0)) {
        cfg.filter = (cfg.filter + 1) % 5;
        changed = true;
    }
    if (g_model.exchange(0)) {
        cfg.showModelId = !cfg.showModelId;
        changed = true;
    }
    if (g_unknown.exchange(0)) {
        cfg.showUnknown = !cfg.showUnknown;
        changed = true;
    }
    if (g_sightToggle.exchange(0)) {
        cfg.lineOfSight = !cfg.lineOfSight;
        g_sight.clear();
        DrainSight();
        changed = true;
    }
    const int distanceDelta = HeldStep(g_keyPlus) + HeldStep(g_keyNumPlus) - HeldStep(g_keyMinus) -
                              HeldStep(g_keyNumMinus);
    if (distanceDelta != 0) {
        cfg.distance += static_cast<float>(distanceDelta * 5);
        if (cfg.distance < 1.0f) cfg.distance = 1.0f;
        if (cfg.maxDistance >= 1.0f && cfg.distance > cfg.maxDistance) cfg.distance = cfg.maxDistance;
        changed = true;
    }
    PracticeInput(player, control);
    const int countDelta = HeldStep(g_keyCountUp) - HeldStep(g_keyCountDown);
    if (countDelta != 0) {
        cfg.maxLabels += countDelta * 5;
        if (cfg.maxLabels < 1) cfg.maxLabels = 1;
        if (cfg.maxLabelsLimit >= 1 && cfg.maxLabels > cfg.maxLabelsLimit) cfg.maxLabels = cfg.maxLabelsLimit;
        changed = true;
    }
    if (changed) config::Save();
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
    if (!hit.complete) return false;
    if (!hit.hit || hit.entity == entity) return true;
    const float dx = hit.x - x;
    const float dy = hit.y - y;
    const float dz = hit.z - z;
    return dx * dx + dy * dy + dz * dz < slack * slack;
}

void DropProbeGuid(int entity, int keep) {
    if (entity == 0 || entity == keep) return;
    if (g_guidKeep.find(entity) != g_guidKeep.end()) return;
    nat::ReleaseGuid(entity);
}

void RememberSight(int entity, bool clear) {
    g_sight[entity] = Sight{clear, GetTickCount64()};
}

bool StartSightProbe(int entity, PendingSight pending, const ScrVec& target) {
    const bool queued = g_pendingSight.find(entity) != g_pendingSight.end();
    if (g_probesLeft <= 0) return false;
    if (!queued && static_cast<int>(g_pendingSight.size()) >= kSightInFlight) return false;
    const int handle = nat::StartLos(g_cam.x, g_cam.y, g_cam.z, target.x, target.y, target.z, pending.ignore,
                                     nat::kProbeMapAndObjects);
    if (handle == 0) return false;
    --g_probesLeft;
    pending.handle = handle;
    g_pendingSight[entity] = pending;
    return true;
}

void PollSight(bool keepResults) {
    // Restart deferred probes after the scan. Erasing and reinserting during
    // unordered_map iteration can revisit the same handle-less entry forever.
    struct Retry {
        int entity = 0;
        PendingSight pending;
    };
    std::vector<Retry> retries;
    for (auto it = g_pendingSight.begin(); it != g_pendingSight.end();) {
        PendingSight pending = it->second;
        const int entity = it->first;
        if (pending.handle == 0) {
            if (keepResults) retries.push_back({entity, pending});
            it = g_pendingSight.erase(it);
            continue;
        }
        nat::ProbeHit hit;
        const int status = nat::PollShape(pending.handle, hit);
        if (status == 1) {
            ++it;
            continue;
        }
        DropProbeGuid(hit.entity, entity);
        if (!keepResults || status != 2 || !nat::Exists(entity)) {
            it = g_pendingSight.erase(it);
            continue;
        }
        const bool clear = pending.stage == 0
                               ? Reaches(hit, entity, pending.centre.x, pending.centre.y, pending.centre.z,
                                         pending.slack)
                               : Reaches(hit, entity, pending.top.x, pending.top.y, pending.top.z, pending.slack);
        if (pending.stage == 0 && !clear) {
            pending.stage = 1;
            pending.handle = 0;
            retries.push_back({entity, pending});
            it = g_pendingSight.erase(it);
            continue;
        }
        RememberSight(entity, clear);
        it = g_pendingSight.erase(it);
    }
    for (Retry& item : retries) {
        const ScrVec target = item.pending.stage == 0 ? item.pending.centre : item.pending.top;
        if (!StartSightProbe(item.entity, item.pending, target)) {
            item.pending.handle = 0;
            g_pendingSight[item.entity] = item.pending;
        }
    }
}

bool InSight(int entity, int player, const ScrVec& centre, const ScrVec& top, float slack) {
    const ULONGLONG now = GetTickCount64();
    const auto cached = g_sight.find(entity);
    if (cached != g_sight.end() && now - cached->second.at < kSightFresh) return cached->second.clear;
    if (g_pendingSight.find(entity) == g_pendingSight.end()) {
        PendingSight pending;
        pending.ignore = player;
        pending.centre = centre;
        pending.top = top;
        pending.slack = slack;
        StartSightProbe(entity, pending, centre);
    }
    // Keep the last finished result while a refresh is in flight. No result yet stays hidden.
    return cached != g_sight.end() && cached->second.clear;
}

void FilterSight(std::vector<Cand>& found, int player) {
    std::sort(found.begin(), found.end(), [](const Cand& a, const Cand& b) { return a.dist < b.dist; });
    std::vector<Cand> kept;
    kept.reserve(found.size());
    for (Cand& cand : found) {
        if (cand.entity == 0 || InSight(cand.entity, player, cand.sightCentre, cand.sightTop, cand.sightSlack))
            kept.push_back(std::move(cand));
    }
    found.swap(kept);
}

void BeginSight() {
    g_cam = nat::CamCoord();
    g_probesLeft = kProbesPerFrame;
    PollSight(true);
    const ULONGLONG now = GetTickCount64();
    if (now - g_sightPrunedAt < 2000) return;
    g_sightPrunedAt = now;
    for (auto it = g_sight.begin(); it != g_sight.end();) {
        if (now - it->second.at > 2000) it = g_sight.erase(it);
        else ++it;
    }
}

void DrainSight() {
    PollSight(false);
}

void RememberGuids(int player, int vehicle, int objects, int pickups, int vehicles, int peds) {
    g_guidKeep.clear();
    if (player != 0) g_guidKeep.insert(player);
    if (vehicle != 0) g_guidKeep.insert(vehicle);
    for (int i = 0; i < objects; ++i) {
        if (g_objects[i] != 0) g_guidKeep.insert(g_objects[i]);
    }
    for (int i = 0; i < pickups; ++i) {
        if (g_pickups[i] != 0) g_guidKeep.insert(g_pickups[i]);
    }
    for (int i = 0; i < vehicles; ++i) {
        if (g_vehicles[i] != 0) g_guidKeep.insert(g_vehicles[i]);
    }
    for (int i = 0; i < peds; ++i) {
        if (g_peds[i] != 0) g_guidKeep.insert(g_peds[i]);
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
    // Pickup entities are already kind 5. Loose guns, armour, documents, spaceship
    // parts and waste barrels are ordinary objects until someone picks them up.
    if (kind == 3 && nat::AttachedParent(entity) == 0 && Collectible(model, name.model)) kind = 5;
    if (!name.known) {
        const ObjectName placed = names::Nearby(pos.x, pos.y, pos.z);
        if (placed.known && !placed.skip) name = placed;
    }
    if (Storefront(name.title)) {
        if (const char* place = names::PlaceNear(pos.x, pos.y, pos.z, 15.0f)) {
            if (practice::Seeking()) return;
            name.title = place;
            name.known = true;
        }
    }
    if (!name.known && (!cfg.showUnknown || practice::Seeking())) return;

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

    ScrVec sightCentre = pos;
    ScrVec sightTop = pos;
    float sightSlack = 0.6f;
    const bool checkSight = cfg.lineOfSight || practice::Seeking();
    if (checkSight) {
        sightCentre.z += 0.3f;
        if (sized) {
            sightCentre = nat::OffsetInWorld(entity, (minimum.x + maximum.x) * 0.5f,
                                             (minimum.y + maximum.y) * 0.5f, (minimum.z + maximum.z) * 0.5f);
            sightSlack = std::min(2.5f, std::max(0.6f, width * 0.5f));
        }
        sightTop.z = top - 0.12f;
    }

    if (!name.known) {
        if (kind == 2) name.title = "Unknown vehicle";
        else if (kind == 1) name.title = "Unknown person";
        else if (kind == 5) name.title = "Unknown item";
        else name.title = "Unknown object";
    }
    const bool hideWord = ignore::Hides(name.title);
    if (hideWord && !cfg.ignoreShowBox) return;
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
    cand.hideWord = hideWord;
    cand.wx = pos.x;
    cand.wy = pos.y;
    cand.wz = pos.z;
    cand.entity = checkSight ? entity : 0;
    cand.sightCentre = sightCentre;
    cand.sightTop = sightTop;
    cand.sightSlack = sightSlack;
    cand.note = NoteFor(model, name, pos.x, pos.y, pos.z);
    cand.title = std::move(name.title);
    cand.model = std::move(name.model);
    out.push_back(std::move(cand));
}

void AddPlaces(const Settings& cfg, float px, float py, float pz, std::vector<Cand>& out) {
    if (!Want(cfg.filter, 4)) return;
    // Places are interior points. A wall between the street and that point is normal,
    // so these names stay visible from outside.
    PlaceMark marks[48];
    const int count = names::CollectPlaces(px, py, pz, cfg.placeDistance, marks, 48);
    for (int i = 0; i < count; ++i) {
        const PlaceMark& mark = marks[i];
        if (!mark.title || !mark.title[0]) continue;
        const bool hideWord = ignore::Hides(mark.title);
        if (hideWord && !cfg.ignoreShowBox) continue;
        const float dx = mark.x - px;
        const float dy = mark.y - py;
        const float dz = mark.z - pz;
        const float dist2 = dx * dx + dy * dy + dz * dz;
        const float gap = std::sqrt(dist2);
        if (gap > cfg.placeDistance) continue;
        bool same = false;
        for (const Cand& other : out) {
            if (other.title != mark.title) continue;
            const float ex = other.wx - mark.x;
            const float ey = other.wy - mark.y;
            const float ez = other.wz - mark.z;
            if (ex * ex + ey * ey + ez * ez < 144.0f) {
                same = true;
                break;
            }
        }
        if (same) continue;
        float sx = 0.0f;
        float sy = 0.0f;
        if (!nat::WorldToScreen(mark.x, mark.y, mark.z + 2.4f, &sx, &sy)) continue;
        if (sx < -0.02f || sx > 1.02f || sy < -0.02f || sy > 1.02f) continue;
        bool stacked = false;
        for (const Cand& other : out) {
            const float ox = sx - other.x;
            const float oy = sy - other.y;
            if (ox * ox + oy * oy < 0.0004f) {
                stacked = true;
                break;
            }
        }
        if (stacked) continue;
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
        cand.hideWord = hideWord;
        cand.title = mark.title;
        cand.wx = mark.x;
        cand.wy = mark.y;
        cand.wz = mark.z;
        ObjectName name;
        name.title = cand.title;
        name.known = true;
        cand.note = NoteFor(0, name, mark.x, mark.y, mark.z);
        out.push_back(std::move(cand));
        if (static_cast<int>(out.size()) >= cfg.maxPlaces) break;
    }
}

void ScanPool(int* handles, int count, int kind, int player, int vehicle, const Settings& cfg, float px,
              float py, float pz, std::unordered_set<int>& seen, std::vector<Cand>& out) {
    if (practice::Seeking()) {
        // Only physical props and pickups can be selected or submitted in Seek.
        if (kind != 3 && kind != 5) return;
    } else if (!Want(cfg.filter, kind)) return;
    for (int i = 0; i < count; ++i) {
        Consider(handles[i], kind, player, vehicle, cfg, px, py, pz, seen, out);
    }
}

void DrawStatus(bool enabled) {
    const std::string reloadNote = reload::Notice();
    const std::string garageNote = garage::Notice();
    const std::string notice = !reloadNote.empty() ? reloadNote : garageNote;
    const char* keys =
        "F2 only what you can see, or through walls\n"
        "F3 icons on the pause map\n"
        "F7 show or hide names\n"
        "F8 objects, vehicles, everything, vehicles only, or items only\n"
        "F9 show or hide the model name\n"
        "F10 show or hide unknown objects\n"
        "F11 reload names and settings\n"
        "F12 save the car, aircraft, or boat you are driving\n"
        "- = distance, 5 m    [ ] how many, 5\n"
        "E / Back / D-pad right look up the yellow name\n"
        "F6 / D-pad right favorite or unfavorite    Delete / down ignore or restore\n"
        "H / D-pad up highlight or unhighlight while the card is open\n"
        "End recall    \\ / Back + right review\n"
        "; / Back + down seek    Delete / down skip\n"
        "Hold Space / RB to speak    F5 / left exit\n"
        "Look up a word, then hold Space / RB to check pronunciation\n"
        "Page Up car    Page Down aircraft    Home boat";
    const Settings& cfg = config::Get();
    std::string primary = "Labels   ";
    if (!enabled) primary += "off";
    else primary += practice::Seeking() ? "Props + Items" : FilterName(cfg.filter);
    if (!practice::Status().empty()) {
        primary += "   ";
        primary += practice::Status();
    }
    primary += "   ";
    primary += Meters(cfg.distance);
    primary += "   show ";
    primary += std::to_string(cfg.maxLabels);
    if (!cfg.showUnknown) primary += "   named only";
    if (!cfg.lineOfSight && !practice::Seeking()) primary += "   through walls";
    if (!cfg.mapBlips) primary += "   map off";
    primary += "   ";
    primary += speech::Engine();
    primary += "   Insert help";
    draw::Status(primary, cfg.showHelp ? keys : "", notice);
}

int CurrentPlayerPed() {
    const int ped = nat::GetPlayerPed(nat::PlayerId());
    if (ped != 0) return ped;
    return nat::PlayerPedId();
}

std::vector<int> g_blips;
const names::Table* g_blipsTable = nullptr;
int g_blipsIgnore = -1;
std::unordered_map<int, int> g_heliBlips;

void RefreshHelicopters(int ignore, int* vehicles, int count) {
    if (!config::Get().mapBlips) {
        for (auto& item : g_heliBlips) nat::RemoveBlip(item.second);
        g_heliBlips.clear();
        return;
    }
    std::unordered_set<int> live;
    for (int i = 0; i < count; ++i) {
        const int veh = vehicles[i];
        if (veh == 0 || veh == ignore || !nat::Exists(veh)) continue;
        if (nat::VehicleClass(veh) != 15) continue;
        live.insert(veh);
        if (g_heliBlips.find(veh) != g_heliBlips.end()) continue;
        const int blip = nat::AddBlipForEntity(veh);
        if (blip == 0) continue;
        nat::BlipSprite(blip, 64);
        nat::BlipColour(blip, 0);
        nat::BlipScale(blip, 0.85f);
        nat::BlipOnMap(blip);
        nat::BlipName(blip, "Helicopter");
        g_heliBlips[veh] = blip;
    }
    for (auto it = g_heliBlips.begin(); it != g_heliBlips.end();) {
        if (live.find(it->first) == live.end()) {
            nat::RemoveBlip(it->second);
            it = g_heliBlips.erase(it);
        } else {
            ++it;
        }
    }
}

void ClearMapBlips() {
    for (int& blip : g_blips) nat::RemoveBlip(blip);
    g_blips.clear();
}

bool HasWord(const char* title, const char* word) {
    return title && word && std::strstr(title, word) != nullptr;
}

bool NearPoint(const PlaceMark& a, const PlaceMark& b, float metres) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return dx * dx + dy * dy < metres * metres;
}

bool SamePlace(const PlaceMark& a, const PlaceMark& b) {
    if (HasWord(a.title, "Casino") && HasWord(b.title, "Casino")) return NearPoint(a, b, 80.0f);
    if (!SameText(a.title, b.title)) return false;
    return NearPoint(a, b, 80.0f);
}

void BlipIcon(const char* title, int& sprite, int& colour) {
    sprite = 1;
    colour = 0;
    if (HasWord(title, "Hospital") || HasWord(title, "Medical") || HasWord(title, "Bay Care")) {
        sprite = 61;
        colour = 1;
    } else if (SameText(title, "Fire Department")) {
        sprite = 436;
        colour = 1;
    } else if (SameText(title, "24/7")) {
        sprite = 52;
        colour = 2;
    } else if (SameText(title, "Gas Station")) {
        sprite = 361;
        colour = 5;
    } else if (HasWord(title, "Casino")) {
        sprite = 679;
        colour = 4;
    } else if (HasWord(title, "Garage") || SameText(title, "Car Park")) {
        sprite = 357;
        colour = 3;
    } else if (SameText(title, "Warehouse") || SameText(title, "Lockup")) {
        sprite = 473;
        colour = 5;
    } else if (HasWord(title, "Meth")) {
        sprite = 140;
        colour = 2;
    } else if (SameText(title, "Farmhouse") || SameText(title, "Ranch") || SameText(title, "Apartment") ||
               SameText(title, "Motel") || SameText(title, "Mansion")) {
        sprite = 40;
        colour = 4;
    } else if (SameText(title, "Sheriff")) {
        colour = 5;
    }
}

void RefreshMapBlips() {
    const Settings& cfg = config::Get();
    const names::Table* table = names::Current().get();
    if (!cfg.mapBlips || table == nullptr) {
        if (!g_blips.empty()) ClearMapBlips();
        g_blipsTable = nullptr;
        return;
    }
    if (g_blipsTable == table && g_blipsIgnore == ignore::Revision()) return;
    ClearMapBlips();
    g_blipsTable = table;
    g_blipsIgnore = ignore::Revision();

    PlaceMark marks[512];
    const int count = names::CollectMapPlaces(marks, 512);
    PlaceMark kept[400];
    int keptCount = 0;
    for (int i = 0; i < count; ++i) {
        bool already = false;
        for (int j = 0; j < keptCount; ++j) {
            if (SamePlace(marks[i], kept[j])) {
                already = true;
                break;
            }
        }
        if (already || keptCount >= 400 || ignore::Hides(marks[i].title ? marks[i].title : "")) continue;
        kept[keptCount] = marks[i];
        ++keptCount;
    }
    for (int i = 0; i < keptCount; ++i) {
        const int blip = nat::AddBlip(kept[i].x, kept[i].y, kept[i].z);
        if (blip == 0) continue;
        int sprite = 60;
        int colour = 3;
        BlipIcon(kept[i].title, sprite, colour);
        nat::BlipSprite(blip, sprite);
        nat::BlipColour(blip, colour);
        nat::BlipScale(blip, 0.85f);
        nat::BlipOnMap(blip);
        nat::BlipName(blip, kept[i].title);
        g_blips.push_back(blip);
    }
}

void ApplyHelpToggle() {
    if (!g_helpToggle.exchange(0)) return;
    config::Get().showHelp = !config::Get().showHelp;
    config::Save();
}

void ApplyMapToggle() {
    if (!g_mapToggle.exchange(0)) return;
    Settings& cfg = config::Get();
    cfg.mapBlips = !cfg.mapBlips;
    if (!cfg.mapBlips) {
        for (auto& item : g_heliBlips) nat::RemoveBlip(item.second);
        g_heliBlips.clear();
    }
    config::Save();
}

void Tick() {
    nat::PollOrphanProbes();
    ApplyMapToggle();
    ApplyHelpToggle();
    RefreshMapBlips();
    if (nat::PlayerSwitchInProgress()) {
        if (practice::Busy()) practice::Stop();
        ClearInput();
        DrainSight();
        g_focusTitle.clear();
        return;
    }
    const int player = CurrentPlayerPed();
    const bool control = player != 0 && nat::PlayerControlOn(nat::PlayerId());
    if (nat::PauseMenu() || nat::Cutscene()) {
        if (practice::Busy()) practice::Stop();
        ClearInput();
        DrainSight();
        g_focusTitle.clear();
        return;
    }
    if (player != g_lastPed && practice::Busy()) practice::Stop();
    ApplyInput(player, control);
    practice::Tick();
    if (practice::Busy() || !config::Get().enabled) StopPronounce();
    else TickPronounce();
    if (player != 0) garage::Tick(player);
    const Settings& cfg = config::Get();
    if (!cfg.enabled) {
        DrainSight();
        g_focusTitle.clear();
        DrawStatus(false);
        return;
    }

    if (player == 0) {
        DrainSight();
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
        DrainSight();
        g_focusTitle.clear();
        DrawStatus(true);
        return;
    }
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
    RememberGuids(player, vehicle, objects, pickups, vehicles, peds);
    if (cfg.lineOfSight || practice::Seeking()) BeginSight();
    else DrainSight();
    ScanPool(g_objects, objects, 3, player, vehicle, cfg, origin.x, origin.y, origin.z, seen, found);
    ScanPool(g_pickups, pickups, 5, player, vehicle, cfg, origin.x, origin.y, origin.z, seen, found);
    ScanPool(g_vehicles, vehicles, 2, player, vehicle, cfg, origin.x, origin.y, origin.z, seen, found);
    RefreshHelicopters(vehicle, g_vehicles, vehicles);
    ScanPool(g_peds, peds, 1, player, vehicle, cfg, origin.x, origin.y, origin.z, seen, found);
    if (cfg.lineOfSight || practice::Seeking()) FilterSight(found, player);

    std::sort(found.begin(), found.end(), [&](const Cand& a, const Cand& b) {
        // Everything still lists people and vehicles, but pickups take the limited slots first.
        if (cfg.filter == 2 && (a.kind == 5) != (b.kind == 5)) return a.kind == 5;
        return a.dist < b.dist;
    });

    std::vector<Cand> shown;
    shown.reserve(std::min(found.size(), static_cast<size_t>(cfg.maxLabels)));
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

    std::vector<Cand> places;
    if (!practice::Seeking()) AddPlaces(cfg, origin.x, origin.y, origin.z, places);
    // Reserve room for place labels before picking a focus or a Seek target.
    const size_t capacity = static_cast<size_t>(draw::kWorldCapacity) - places.size();
    if (shown.size() > capacity) shown.resize(capacity);

    const Cand* focus = nullptr;
    float best = 0.05f;
    float focusRange = cfg.distance;
    auto nearer = [&](const Cand& cand, float range) {
        if (cand.screen < best) {
            best = cand.screen;
            focus = &cand;
            focusRange = range;
        }
    };
    for (const Cand& cand : shown) nearer(cand, cfg.distance);
    for (const Cand& cand : places) nearer(cand, cfg.placeDistance);

    // World labels need the current frame's panel bounds when Insert is pressed.
    DrawStatus(true);
    draw::BeginWorld(static_cast<int>(shown.size() + places.size()));
    auto paint = [&](const Cand& cand, bool focused, float range) {
        WorldLabel label;
        label.x = cand.x;
        label.y = cand.y;
        label.dist = cand.dist;
        label.maxDist = range;
        label.kind = cand.kind;
        label.focused = focused;
        label.known = cand.known;
        label.highlight = !practice::Busy() && !cand.hideWord && highlight::Has(cand.title);
        if (practice::Busy() || cand.hideWord) {
            char meters[32];
            std::snprintf(meters, sizeof(meters), "%.1f m", cand.dist);
            label.title = meters;
            label.detail.clear();
        } else {
            label.title = label.highlight ? "* " + cand.title : cand.title;
            label.detail = DetailOf(cand, cfg);
        }
        draw::World(label);
    };
    for (const Cand& cand : shown) {
        if (focus == &cand) continue;
        paint(cand, false, cfg.distance);
    }
    for (const Cand& cand : places) {
        if (focus == &cand) continue;
        paint(cand, false, cfg.placeDistance);
    }
    if (focus) paint(*focus, true, focusRange);
    g_focusTitle = focus && !focus->title.empty() ? focus->title : std::string();
    g_lexicon.clear();
    for (const Cand& cand : shown) {
        if (!cand.title.empty()) g_lexicon.push_back(cand.title);
    }
    practice::SetLexicon(g_lexicon);
    if (practice::Recall()) practice::Focus(g_focusTitle);
    if (practice::Seeking()) {
        std::vector<std::string> titles;
        titles.reserve(shown.size());
        for (const Cand& cand : shown) {
            if (!cand.hideWord) titles.push_back(cand.title);
        }
        practice::Nearby(titles);
    }
    const char* zone = names::Zone(origin.x, origin.y, origin.z);
    if (!practice::Busy() && zone && zone[0]) draw::Corner(zone);
}

}  // namespace

void FlushSettings() { config::Save(); }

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
    else if (key == VK_F12) garage::RequestSave();
    else if (key == VK_PRIOR) garage::RequestCall(0);
    else if (key == VK_NEXT) garage::RequestCall(1);
    else if (key == VK_HOME) garage::RequestCall(2);
    else if (key == VK_F2) g_sightToggle.store(1);
    else if (key == VK_F3) g_mapToggle.store(1);
    else if (key == VK_INSERT) g_helpToggle.store(1);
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
    const bool favoritesLoaded = fav::Load(directory) >= 0;
    ignore::Load(directory);
    highlight::Load(directory);
    if (!practice::Load(directory) || !favoritesLoaded) {
        gloss::ShowNote("", "收藏或复习文件读取失败，请检查后按 F11。", false);
    }
    garage::Load(directory);
    const int count = names::Load(directory);
    modlog::Write("ready, " + std::to_string(count) + " english names");
    reload::Start(directory);
    while (true) {
        reload::Poll();
        Tick();
        shv::ScriptWait(0);
    }
}
