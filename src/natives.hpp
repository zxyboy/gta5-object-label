#pragma once

#include "shv.hpp"

#include <cstdint>
#include <cstring>
#include <type_traits>

// Script native vectors are three floats on 8-byte slots.
struct ScrVec {
    float x;
    unsigned int pad0;
    float y;
    unsigned int pad1;
    float z;
    unsigned int pad2;
};

namespace nat {

constexpr unsigned long long kPlayerPedId = 0xD80958FC74E988A6;
constexpr unsigned long long kPlayerId = 0x4F8644AF03D0E0D6;
constexpr unsigned long long kGetPlayerPed = 0x43A66C31C68491C0;
constexpr unsigned long long kIsPlayerControlOn = 0x49C32D60007AFA47;
constexpr unsigned long long kPlayerSwitchInProgress = 0xD9D2CFFF49FAB35F;
constexpr unsigned long long kDoesEntityExist = 0x7239B21A38F536BA;
constexpr unsigned long long kGetEntityCoords = 0x3FEF770D40960D5A;
constexpr unsigned long long kGetEntityModel = 0x9F47B058362C84B5;
constexpr unsigned long long kGetEntityType = 0x8ACD366038D14505;
constexpr unsigned long long kIsEntityOnScreen = 0xE659E47AF827484B;
constexpr unsigned long long kIsEntityVisible = 0x47D6F43D77935C75;
constexpr unsigned long long kIsEntityAttachedToEntity = 0xEFBE71898A993728;
constexpr unsigned long long kGetEntityAttachedTo = 0x48C2BED9180FE123;
constexpr unsigned long long kIsPedAPlayer = 0x12534C348C6CB68B;
constexpr unsigned long long kIsPedInAnyVehicle = 0x997ABD671D25CA0B;
constexpr unsigned long long kGetVehiclePedIsIn = 0x9A9112A0FE9A4713;
constexpr unsigned long long kGetDisplayNameFromVehicleModel = 0xB215AAC32D25D019;
constexpr unsigned long long kGetLabelText = 0x7B5280EBA9840C72;
constexpr unsigned long long kGetModelDimensions = 0x03E8D3D5F549087A;
constexpr unsigned long long kOffsetFromWorld = 0x2274BC1C4885E333;
constexpr unsigned long long kGetScreenCoord = 0x34E82F05DF2974F5;
constexpr unsigned long long kGetActualScreenResolution = 0x873C9F3104101DD3;
constexpr unsigned long long kDrawRect = 0x3A618A217E5154F0;
constexpr unsigned long long kBeginText = 0x25FBB336DF1804CB;
// PLAYER_NAME inserts the bytes as written. KEYBOARD_DISPLAY treats a leading
// digit as a zone id, so "3.4 m" was drawn as "Strawberry 3.4 m".
constexpr unsigned long long kAddTextLiteral = 0x6C188BE134E074AA;
constexpr unsigned long long kEndText = 0xCD015E5BB0D96A57;
constexpr unsigned long long kBeginTextWidth = 0x54CE8AC98E120CAB;
constexpr unsigned long long kEndTextWidth = 0x85F061DA64ED2F67;
constexpr unsigned long long kSetTextFont = 0x66E0276CC5F6B9DA;
constexpr unsigned long long kSetTextScale = 0x07C837F9A01C34C9;
constexpr unsigned long long kSetTextColour = 0xBE6B23FFA53FB442;
constexpr unsigned long long kSetTextCentre = 0xC02F4DBFB51D988B;
constexpr unsigned long long kSetTextOutline = 0x2513DFB0FB8400FE;
constexpr unsigned long long kSetTextDropshadow = 0x465C84BC39F1C351;
constexpr unsigned long long kSetTextWrap = 0x63145D9C883A1A70;
constexpr unsigned long long kIsPauseMenuActive = 0xB0034A223497FFCB;
constexpr unsigned long long kIsCutsceneActive = 0x991251AFC3981F84;
constexpr unsigned long long kGetMissionFlag = 0xA33CDCCDA663159E;
constexpr unsigned long long kGetPlayerWantedLevel = 0xE28E54788CE8F12D;
constexpr unsigned long long kDisableControlAction = 0xFE99B66D079CF6BC;
constexpr unsigned long long kIsControlPressed = 0xF3A21BCD95725A4A;
constexpr unsigned long long kIsDisabledControlPressed = 0xE2587F8CBBD87B1D;
constexpr unsigned long long kIsControlJustPressed = 0x580417101DDB492F;
constexpr unsigned long long kIsDisabledControlJustPressed = 0x91AEF906BCA88877;
constexpr unsigned long long kUsingKeyboard = 0xA571D46727E2B718;
constexpr unsigned long long kGetFinalRenderedCamCoord = 0xA200EB1EE790F448;
constexpr unsigned long long kGetOffsetInWorld = 0x1899F328B0E12848;
constexpr unsigned long long kStartLosProbe = 0x7EE9F5D83DD4F90E;
constexpr unsigned long long kStartExpensiveLosProbe = 0x377906D8A31E5586;
constexpr unsigned long long kGetShapeTestResult = 0x3D87450E15D98694;
constexpr unsigned long long kReleaseScriptGuid = 0x2B3334BCA57CD799;
constexpr unsigned long long kGetVehicleClass = 0x29439776AAA00A62;
constexpr unsigned long long kAddBlipForCoord = 0x5A039BB0BCA604B6;
constexpr unsigned long long kAddBlipForEntity = 0x5CDE92C702A8FCE7;
constexpr unsigned long long kSetBlipSprite = 0xDF735600A4696DAF;
constexpr unsigned long long kSetBlipColour = 0x03D7FB09E75D6B7E;
constexpr unsigned long long kSetBlipDisplay = 0x9029B2F3DA924928;
constexpr unsigned long long kSetBlipShortRange = 0xBE8BE4FE60E27B72;
constexpr unsigned long long kSetBlipScale = 0xD38744167B2FA257;
constexpr unsigned long long kBeginBlipName = 0xF9113A30DE5C6670;
constexpr unsigned long long kEndBlipName = 0xBC38B49BCB83BC9B;
constexpr unsigned long long kRemoveBlip = 0x86A652570E5F25DD;

// Shape test flags: 1 map, 16 objects. Options 7 let glass, see-through and
// non-colliding surfaces pass.
constexpr int kProbeMapAndObjects = 1 | 16;
constexpr int kProbeOptions = 7;

template <typename T>
void Push(T value) {
    static_assert(sizeof(T) <= sizeof(unsigned long long), "native arg too wide");
    unsigned long long bits = 0;
    std::memcpy(&bits, &value, sizeof(T));
    shv::NativePush64(bits);
}

inline void CallRaw(unsigned long long hash) { shv::NativeInit(hash); }

template <typename R>
R Read(unsigned long long* result) {
    if (!result) return R{};
    if constexpr (std::is_pointer_v<R>) {
        return *reinterpret_cast<R*>(result);
    } else if constexpr (std::is_same_v<R, ScrVec>) {
        return *reinterpret_cast<ScrVec*>(result);
    } else {
        R out{};
        std::memcpy(&out, result, sizeof(R));
        return out;
    }
}

template <typename... Args>
void Call(unsigned long long hash, Args... args) {
    shv::NativeInit(hash);
    (Push(args), ...);
    shv::NativeCall();
}

template <typename R>
R Invoke(unsigned long long hash) {
    shv::NativeInit(hash);
    return Read<R>(shv::NativeCall());
}

template <typename R, typename A0>
R Invoke(unsigned long long hash, A0 a0) {
    shv::NativeInit(hash);
    Push(a0);
    return Read<R>(shv::NativeCall());
}

template <typename R, typename A0, typename A1>
R Invoke(unsigned long long hash, A0 a0, A1 a1) {
    shv::NativeInit(hash);
    Push(a0);
    Push(a1);
    return Read<R>(shv::NativeCall());
}

template <typename R, typename A0, typename A1, typename A2>
R Invoke(unsigned long long hash, A0 a0, A1 a1, A2 a2) {
    shv::NativeInit(hash);
    Push(a0);
    Push(a1);
    Push(a2);
    return Read<R>(shv::NativeCall());
}

template <typename R, typename A0, typename A1, typename A2, typename A3>
R Invoke(unsigned long long hash, A0 a0, A1 a1, A2 a2, A3 a3) {
    shv::NativeInit(hash);
    Push(a0);
    Push(a1);
    Push(a2);
    Push(a3);
    return Read<R>(shv::NativeCall());
}

template <typename R, typename A0, typename A1, typename A2, typename A3, typename A4>
R Invoke(unsigned long long hash, A0 a0, A1 a1, A2 a2, A3 a3, A4 a4) {
    shv::NativeInit(hash);
    Push(a0);
    Push(a1);
    Push(a2);
    Push(a3);
    Push(a4);
    return Read<R>(shv::NativeCall());
}

template <typename R, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5,
          typename A6, typename A7>
R Invoke(unsigned long long hash, A0 a0, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7) {
    shv::NativeInit(hash);
    Push(a0);
    Push(a1);
    Push(a2);
    Push(a3);
    Push(a4);
    Push(a5);
    Push(a6);
    Push(a7);
    return Read<R>(shv::NativeCall());
}

template <typename R, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5,
          typename A6, typename A7, typename A8>
R Invoke(unsigned long long hash, A0 a0, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8) {
    shv::NativeInit(hash);
    Push(a0);
    Push(a1);
    Push(a2);
    Push(a3);
    Push(a4);
    Push(a5);
    Push(a6);
    Push(a7);
    Push(a8);
    return Read<R>(shv::NativeCall());
}

inline int PlayerPedId() { return Invoke<int>(kPlayerPedId); }

inline int PlayerId() { return Invoke<int>(kPlayerId); }

inline int GetPlayerPed(int player) { return Invoke<int>(kGetPlayerPed, player); }

inline bool PlayerControlOn(int player) { return Invoke<int>(kIsPlayerControlOn, player) != 0; }

inline bool PlayerSwitchInProgress() { return Invoke<int>(kPlayerSwitchInProgress) != 0; }

inline bool Exists(int entity) { return Invoke<int>(kDoesEntityExist, entity) != 0; }

inline ScrVec Coords(int entity) { return Invoke<ScrVec>(kGetEntityCoords, entity, 1); }

inline unsigned int Model(int entity) {
    return Invoke<unsigned int>(kGetEntityModel, entity);
}

inline int EntityType(int entity) { return Invoke<int>(kGetEntityType, entity); }

inline bool OnScreen(int entity) { return Invoke<int>(kIsEntityOnScreen, entity) != 0; }

inline bool Visible(int entity) { return Invoke<int>(kIsEntityVisible, entity) != 0; }

inline bool AttachedTo(int from, int to) {
    return Invoke<int>(kIsEntityAttachedToEntity, from, to) != 0;
}

inline int AttachedParent(int entity) { return Invoke<int>(kGetEntityAttachedTo, entity); }

inline bool PedIsPlayer(int ped) { return Invoke<int>(kIsPedAPlayer, ped) != 0; }

inline bool PedInVehicle(int ped) { return Invoke<int>(kIsPedInAnyVehicle, ped, 0) != 0; }

inline int VehiclePedIsIn(int ped) { return Invoke<int>(kGetVehiclePedIsIn, ped, 0); }

inline const char* VehicleLabelKey(unsigned int model) {
    return Invoke<const char*>(kGetDisplayNameFromVehicleModel, model);
}

inline const char* LabelText(const char* key) {
    return Invoke<const char*>(kGetLabelText, key);
}

inline void ModelDimensions(unsigned int model, ScrVec* minimum, ScrVec* maximum) {
    Invoke<int>(kGetModelDimensions, model, minimum, maximum);
}

inline ScrVec OffsetFromWorld(int entity, float x, float y, float z) {
    return Invoke<ScrVec>(kOffsetFromWorld, entity, x, y, z);
}

inline bool WorldToScreen(float x, float y, float z, float* sx, float* sy) {
    return Invoke<int>(kGetScreenCoord, x, y, z, sx, sy) != 0;
}

inline void Rect(float x, float y, float w, float h, int r, int g, int b, int a) {
    Invoke<int>(kDrawRect, x, y, w, h, r, g, b, a, 0);
}

inline void TextFont(int font) { Invoke<int>(kSetTextFont, font); }

inline void TextScale(float scale) { Invoke<int>(kSetTextScale, scale, scale); }

inline void TextColour(int r, int g, int b, int a) { Invoke<int>(kSetTextColour, r, g, b, a); }

inline void TextCentre(bool centre) { Invoke<int>(kSetTextCentre, centre ? 1 : 0); }

inline void TextOutline() { Invoke<int>(kSetTextOutline); }

inline void TextShadow() { Invoke<int>(kSetTextDropshadow, 1, 0, 0, 0, 180); }

inline void TextWrap() { Invoke<int>(kSetTextWrap, 0.0f, 1.0f); }

// STRING is the area-name slot: a component that starts with a digit, such as
// "2.2 m", is replaced by the current district ("Strawberry") and the distance
// is drawn after it. CELL_EMAIL_BCON is a chain of plain "~a~" slots.
inline void TextBegin() { Invoke<int>(kBeginText, "CELL_EMAIL_BCON"); }

inline void TextAdd(const char* text) { Invoke<int>(kAddTextLiteral, text); }

inline void TextEnd(float x, float y) { Invoke<int>(kEndText, x, y, 0); }

inline float TextWidth(const char* text, int font, float scale) {
    TextFont(font);
    TextScale(scale);
    Invoke<int>(kBeginTextWidth, "CELL_EMAIL_BCON");
    TextAdd(text);
    return Invoke<float>(kEndTextWidth, 1);
}

inline bool ControlJustPressed(int pad, int control) {
    return Invoke<int>(kIsControlJustPressed, pad, control) != 0;
}

inline bool DisabledControlJustPressed(int pad, int control) {
    return Invoke<int>(kIsDisabledControlJustPressed, pad, control) != 0;
}

inline bool Held(int control) {
    return Invoke<int>(kIsControlPressed, 0, control) || Invoke<int>(kIsDisabledControlPressed, 0, control);
}

inline void Disable(int control) { Call(kDisableControlAction, 0, control, 1); }

inline bool OnMission() { return Invoke<int>(kGetMissionFlag) != 0; }

inline bool Wanted() { return Invoke<int>(kGetPlayerWantedLevel, PlayerId()) > 0; }

inline bool UsingKeyboard(int pad) { return Invoke<int>(kUsingKeyboard, pad) != 0; }

inline bool PauseMenu() { return Invoke<int>(kIsPauseMenuActive) != 0; }

inline bool Cutscene() { return Invoke<int>(kIsCutsceneActive) != 0; }

inline ScrVec CamCoord() { return Invoke<ScrVec>(kGetFinalRenderedCamCoord); }

inline ScrVec OffsetInWorld(int entity, float x, float y, float z) {
    return Invoke<ScrVec>(kGetOffsetInWorld, entity, x, y, z);
}

struct ProbeHit {
    bool complete = false;
    bool hit = false;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    int entity = 0;
};

inline void ReleaseGuid(int entity) {
    if (entity != 0) Call(kReleaseScriptGuid, entity);
}

// 0 invalid, 1 pending, 2 complete. The handle stays live until this returns 0 or 2.
inline int PollShape(int handle, ProbeHit& out) {
    out = {};
    if (handle == 0) return 0;
    int hit = 0;
    ScrVec end{};
    ScrVec normal{};
    int entity = 0;
    const int status = Invoke<int>(kGetShapeTestResult, handle, &hit, &end, &normal, &entity);
    if (status != 2) return status;
    out.complete = true;
    out.hit = hit != 0;
    out.x = end.x;
    out.y = end.y;
    out.z = end.z;
    out.entity = entity;
    return 2;
}

inline int StartLos(float x1, float y1, float z1, float x2, float y2, float z2, int ignore, int flags,
                    int options = kProbeOptions) {
    return Invoke<int>(kStartLosProbe, x1, y1, z1, x2, y2, z2, flags, ignore, options);
}

struct OrphanProbe {
    int handle = 0;
    int keep = 0;
};

inline OrphanProbe* OrphanProbes() {
    static OrphanProbe slots[16];
    return slots;
}

inline void PollOrphanProbes() {
    OrphanProbe* slots = OrphanProbes();
    for (int i = 0; i < 16; ++i) {
        if (slots[i].handle == 0) continue;
        ProbeHit hit;
        const int status = PollShape(slots[i].handle, hit);
        if (status == 1) continue;
        slots[i] = {};
    }
}

inline void KeepOrphanProbe(int handle, int keep) {
    if (handle == 0) return;
    PollOrphanProbes();
    OrphanProbe* slots = OrphanProbes();
    for (int i = 0; i < 16; ++i) {
        if (slots[i].handle != 0) continue;
        slots[i].handle = handle;
        slots[i].keep = keep;
        return;
    }
    // Every slot is busy. Finish this handle here so the shape-test pool cannot fill up.
    ProbeHit hit;
    int status = 1;
    while (status == 1) status = PollShape(handle, hit);
    if (hit.entity != 0 && hit.entity != keep) ReleaseGuid(hit.entity);
}

inline ProbeHit Probe(float x1, float y1, float z1, float x2, float y2, float z2, int ignore, int flags,
                      int options = kProbeOptions) {
    ProbeHit out;
    const int handle = Invoke<int>(kStartExpensiveLosProbe, x1, y1, z1, x2, y2, z2, flags, ignore, options);
    if (handle == 0) return out;
    int status = 1;
    for (int i = 0; i < 8 && status == 1; ++i) status = PollShape(handle, out);
    if (status == 1) {
        KeepOrphanProbe(handle, ignore);
        return {};
    }
    return out;
}

inline ProbeHit Probe(float x1, float y1, float z1, float x2, float y2, float z2, int ignore) {
    return Probe(x1, y1, z1, x2, y2, z2, ignore, kProbeMapAndObjects);
}

inline int VehicleClass(int vehicle) { return Invoke<int>(kGetVehicleClass, vehicle); }

inline int AddBlip(float x, float y, float z) {
    return Invoke<int>(kAddBlipForCoord, x, y, z);
}

inline int AddBlipForEntity(int entity) { return Invoke<int>(kAddBlipForEntity, entity); }

inline void BlipSprite(int blip, int sprite) { Invoke<int>(kSetBlipSprite, blip, sprite); }

inline void BlipColour(int blip, int colour) { Invoke<int>(kSetBlipColour, blip, colour); }

// 3 is the pause map only. The bottom-left minimap stays clear.
inline void BlipOnMap(int blip) {
    Invoke<int>(kSetBlipDisplay, blip, 3);
    Invoke<int>(kSetBlipShortRange, blip, 0);
}

inline void BlipScale(int blip, float scale) { Invoke<int>(kSetBlipScale, blip, scale); }

inline void BlipName(int blip, const char* name) {
    Invoke<int>(kBeginBlipName, "CELL_EMAIL_BCON");
    Invoke<int>(kAddTextLiteral, name);
    Invoke<int>(kEndBlipName, blip);
}

inline void RemoveBlip(int& blip) {
    if (blip == 0) return;
    Invoke<int>(kRemoveBlip, &blip);
}

}  // namespace nat
