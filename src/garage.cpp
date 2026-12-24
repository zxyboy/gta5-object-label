#include "garage.hpp"

#include "log.hpp"
#include "names.hpp"
#include "natives.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace garage {
namespace {

constexpr unsigned long long kEntityDead = 0x5F9532F3B5CC2551;
// Engine health is 1000 when new. Below 400 the engine smokes.
constexpr unsigned long long kEngineHealth = 0xC45D23BAF168AAB8;
constexpr unsigned long long kWantedLevel = 0xE28E54788CE8F12D;
constexpr unsigned long long kPlayerDead = 0x424D4687FA1E5652;
constexpr unsigned long long kPlayerArrested = 0x388A47C51ABDAC8E;
constexpr unsigned long long kRequestModel = 0x963D27A58DF860AC;
constexpr unsigned long long kHasModelLoaded = 0x98A4EB5D89A0C952;
constexpr unsigned long long kModelNoLonger = 0xE532F5D78798DAAB;
constexpr unsigned long long kModelIsVehicle = 0x19AAC8F07BFEC53E;
constexpr unsigned long long kCreateVehicle = 0xAF35D0D2583051B0;
constexpr unsigned long long kCreatePed = 0xD49F9B0955C367DE;
constexpr unsigned long long kDeleteEntity = 0xAE3CBE5BF394C9C9;
constexpr unsigned long long kMissionEntity = 0xAD738C3085FE7E11;
constexpr unsigned long long kNoLonger = 0xB736A491E64A32CF;
constexpr unsigned long long kSetCoords = 0x06843DA7060A026B;
// SET_ENTITY_COORDS plants a vehicle once it is close to the ground. Exact placement does not.
constexpr unsigned long long kSetCoordsExact = 0x239A3351AC1DA385;
constexpr unsigned long long kFreezeEntity = 0x428CA6DBD1094446;
constexpr unsigned long long kSetVelocity = 0x1C99BB7B6E96D16F;
constexpr unsigned long long kEntityCollision = 0x1A9205C1B9EE827F;
constexpr unsigned long long kGetHeading = 0xE83D4F9BA2A38914;
constexpr unsigned long long kCamRot = 0x837765A25378F0BB;
constexpr unsigned long long kSetHeading = 0x8E2530AA8ADA980E;
constexpr unsigned long long kGetSpeed = 0xD5037BA82E12416F;
constexpr unsigned long long kInAir = 0x886E37EC497200B6;
constexpr unsigned long long kScenario = 0x142A02425FF02BD9;
constexpr unsigned long long kIntoVehicle = 0xF75B0D629E1C063D;
constexpr unsigned long long kPedInVehicle = 0xA3EE4A07279BB9DB;
constexpr unsigned long long kSeatPed = 0xBB40DD2270B65366;
constexpr unsigned long long kLeaveVehicle = 0xD3DBCE61A490BE02;
constexpr unsigned long long kWalkTo = 0x15D3A79D4E44B913;
constexpr unsigned long long kKeepTask = 0x971D38760FBC02EF;
constexpr unsigned long long kPedNoLonger = 0x2595DD4236549CE3;
constexpr unsigned long long kResetLastVehicle = 0xBB8DE8CF6A8DD8BB;
constexpr unsigned long long kCombat = 0x9F7794730795E019;
constexpr unsigned long long kSeeing = 0xF29CF591C4BF6CEE;
constexpr unsigned long long kHearing = 0x33A8F7F7D5F7F33C;
constexpr unsigned long long kSpeech = 0x8E04FEDD28D42462;
constexpr unsigned long long kDriveTo = 0x158BB33F920D360C;
constexpr unsigned long long kTempAction = 0xC429DCEEB339E129;
constexpr unsigned long long kPhoneTimed = 0x5EE02954A14C69DB;
// 1 map, 2 vehicles, 16 objects, 256 foliage. A rotor hits all of these.
constexpr int kLandingProbe = 1 | 2 | 16 | 256;
constexpr unsigned long long kRequestCollision = 0x07503F7948F491A7;
constexpr unsigned long long kWaterLevel = 0x8EE6B53CE13A9794; // GET_WATER_HEIGHT_NO_WAVES
constexpr unsigned long long kHeliBlades = 0xA178472EBB8AE60D;
constexpr unsigned long long kHeliMission = 0xDAD029E187A2BEB4;
constexpr unsigned long long kPlaneMission = 0x23703CD154E83B88;
constexpr unsigned long long kBoatMission = 0x15C86013127CE63F;
constexpr unsigned long long kBlocking = 0x9F8AA94D6D97DBF4;
constexpr unsigned long long kFlee = 0x70A2D1137C8ED7C9;
constexpr unsigned long long kInvincible = 0x3882114BDE571AD4;
constexpr unsigned long long kRoadNode = 0xFF071FB798B803B0;
constexpr unsigned long long kClassFromModel = 0xDEDF1C8BD47C2200;
constexpr unsigned long long kModKit = 0x1F2AA07F00B3217A;
constexpr unsigned long long kGetModKit = 0x6325D1A044AE510D;
constexpr unsigned long long kGetMod = 0x772960298DA26FDB;
constexpr unsigned long long kSetMod = 0x6AF0636DDEDCB6DD;
constexpr unsigned long long kModVariation = 0xB3924ECD70E095DC;
constexpr unsigned long long kToggleMod = 0x2A1F4F37F95BAD08;
constexpr unsigned long long kToggleOn = 0x84B233A8C8FC8AE7;
constexpr unsigned long long kGetColours = 0xA19435F193E081AC;
constexpr unsigned long long kSetColours = 0x4F1D4BE3A7F24601;
constexpr unsigned long long kGetExtraColours = 0x3BC4245933A166F7;
constexpr unsigned long long kSetExtraColours = 0x2036F561ADD12E33;
constexpr unsigned long long kPrimaryCustom = 0xF095C0405307B21B;
constexpr unsigned long long kSecondaryCustom = 0x910A32E7AAD2656C;
constexpr unsigned long long kGetPrimaryRgb = 0xB64CF2CCA9D95F52;
constexpr unsigned long long kGetSecondaryRgb = 0x8389CD56CA8072DC;
constexpr unsigned long long kSetPrimaryRgb = 0x7141766F91D15BEA;
constexpr unsigned long long kSetSecondaryRgb = 0x36CED73BFED89754;
constexpr unsigned long long kGetPlate = 0x7CE1CCB9B293020E;
constexpr unsigned long long kSetPlate = 0x95A88F0B409CDA47;
constexpr unsigned long long kGetPlateIndex = 0xF11BC2DD9A3E7195;
constexpr unsigned long long kSetPlateIndex = 0x9088EB5A43FFB0A1;
constexpr unsigned long long kGetWheelType = 0xB3ED1BFB4BE636DC;
constexpr unsigned long long kSetWheelType = 0x487EB21CC7295BA1;
constexpr unsigned long long kGetTint = 0x0EE21293DAD47C95;
constexpr unsigned long long kSetTint = 0x57C51E6BAD752696;
constexpr unsigned long long kGetLivery = 0x2BB9230590DA5E8A;
constexpr unsigned long long kSetLivery = 0x60BF608F1B8CD1B6;
constexpr unsigned long long kGetLivery2 = 0x60190048C0764A26;
constexpr unsigned long long kSetLivery2 = 0xA6D3A8750DC73270;
constexpr unsigned long long kGetXenon = 0x3DFF319A831E0CDB;
constexpr unsigned long long kSetXenon = 0xE41033B25D003A07;
constexpr unsigned long long kGetInterior = 0x7D1464D472D32136;
constexpr unsigned long long kSetInterior = 0xF40DD601A65F7F19;
constexpr unsigned long long kGetDashboard = 0xB7635E80A5C31BFF;
constexpr unsigned long long kSetDashboard = 0x6089CDF6A57F326C;
constexpr unsigned long long kTyresBurst = 0x678B9BB8C3F58FEB;
constexpr unsigned long long kSetTyresBurst = 0xEB9DC3C7D8596C46;
constexpr unsigned long long kExtraOn = 0xD2E6822DBFD6C8BD;
constexpr unsigned long long kSetExtra = 0x7EE3A3C5E4A40CC9;
constexpr unsigned long long kNeonOn = 0x8C4B92553E4766A5;
constexpr unsigned long long kSetNeon = 0x2AA720E4287BF269;
constexpr unsigned long long kGetNeon = 0x7619EEE8C886757F;
constexpr unsigned long long kSetNeonColour = 0x8E0A582209A62695;
constexpr unsigned long long kGetSmoke = 0xB635392A4938B3C3;
constexpr unsigned long long kSetSmoke = 0xB5BA80F839791C0F;
constexpr unsigned long long kFixed = 0x115722B1B9C14C1C;
constexpr unsigned long long kOnGround = 0x49733E92263139D1;
constexpr unsigned long long kEngineOn = 0x2497C4717C8B881E;
constexpr unsigned long long kForwardSpeed = 0xAB54A438726D25D5;
constexpr unsigned long long kHandbrake = 0x684785568EF26A22;
constexpr unsigned long long kDoors = 0xB664292EAECF7FA6;
constexpr unsigned long long kOwned = 0x2B5F9D2AF1F1722D;
constexpr unsigned long long kStolen = 0x67B2C79AA7FF5738;
constexpr unsigned long long kWanted = 0xF7EC25A3EBEEC726;
constexpr unsigned long long kBlipDisplay = 0x9029B2F3DA924928;
constexpr unsigned long long kBlipShort = 0xBE8BE4FE60E27B72;

constexpr int kModCount = 50;
// Stay on the road and ignore red lights. Overtake cars queued at a light
// instead of waiting behind them (4, 8), stop for people, steer around people
// and objects, change lanes around a blocked one.
// 256 (leave the road to avoid something) is not set; that threw cars off bridges.
constexpr int kDriveStyle = 2 | 4 | 8 | 16 | 32 | 262144 | 524288;
constexpr unsigned long long kDriverAbility = 0xB195FFA8042FC5C3;
constexpr unsigned long long kDriverAggression = 0xA731F608CA104E3C;
constexpr unsigned long long kCruiseSpeed = 0x5C9B84BD7D31D908;
constexpr ULONGLONG kCallDuration = 4200;

constexpr int kSlotCount = 9;
const char* kSections[kSlotCount] = {
    "michael", "michael_air", "michael_boat", "franklin", "franklin_air", "franklin_boat",
    "trevor", "trevor_air", "trevor_boat"};

struct Slot {
    bool used = false;
    unsigned int model = 0;
    std::string plate;
    int plateIndex = 0;
    int color1 = 0;
    int color2 = 0;
    int pearl = 0;
    int wheelColor = 0;
    int wheelType = 0;
    int tint = 0;
    int livery = -1;
    int livery2 = -1;
    int interior = -1;
    int dashboard = -1;
    int xenon = -1;
    int canBurst = -1;
    bool customPrimary = false;
    bool customSecondary = false;
    int pr = 0;
    int pg = 0;
    int pb = 0;
    int sr = 0;
    int sg = 0;
    int sb = 0;
    int neon = 0;
    int neonR = 0;
    int neonG = 0;
    int neonB = 0;
    int smokeR = 255;
    int smokeG = 255;
    int smokeB = 255;
    bool wheelCustom = false;
    int toggles = 0;
    int extras = 0;
    int mods[kModCount];

    Slot() {
        for (int& mod : mods) mod = -1;
    }
};

enum class Phase { Idle, Phone, WaitModel, Drive, Drop };

std::wstring g_directory;
Slot g_slots[kSlotCount];
int g_live[kSlotCount] = {};
int g_driver = 0;
int g_blip = 0;
int g_active = -1;
Phase g_phase = Phase::Idle;
ULONGLONG g_phaseAt = 0;
ULONGLONG g_retaskAt = 0;
int g_driverTries = 0;
int g_callLine = 0;
bool g_spoke = false;
int g_repaint = 0;
int g_repaintSlot = -1;
int g_repaintLeft = 0;
int g_mode = 0;
bool g_landing = false;
bool g_hoverOn = false;
float g_hoverX = 0.0f;
float g_hoverY = 0.0f;
float g_hoverZ = 0.0f;
float g_hoverHead = 0.0f;
float g_skid = 1.3f;
float g_flySpeed = 0.0f;
ULONGLONG g_touchAt = 0;
bool g_padBusy = false;
ULONGLONG g_dropAt = 0;
ULONGLONG g_bladeSince = 0;
float g_routeSpeed = 0.0f;
bool g_yielding = false;
ULONGLONG g_nextCheck = 0;
ULONGLONG g_stillSince = 0;
bool g_havePad = false;
bool g_rescan = false;
float g_badX = 0.0f;
float g_badY = 0.0f;
ULONGLONG g_badUntil = 0;
float g_padX = 0.0f;
float g_padY = 0.0f;
float g_padZ = 0.0f;
ScrVec g_aim{}; // Player position used to choose the current destination.
std::string g_notice;
ULONGLONG g_noticeAt = 0;
std::atomic<int> g_save{0};
std::atomic<int> g_call{0};

void Say(const char* text) {
    g_notice = text ? text : "";
    g_noticeAt = GetTickCount64();
    if (text && text[0]) modlog::Write(std::string("garage: ") + text);
}

int CharacterOf(unsigned int model) {
    if (model == names::Hash("player_zero")) return 0;
    if (model == names::Hash("player_one")) return 1;
    if (model == names::Hash("player_two")) return 2;
    return -1;
}

bool PlayerWanted() { return nat::Invoke<int>(kWantedLevel, nat::PlayerId()) > 0; }

void Tough(int entity, bool on) {
    if (entity == 0 || !nat::Exists(entity)) return;
    nat::Invoke<int>(kInvincible, entity, on ? 1 : 0);
}

bool Unavailable(int player) {
    const int id = nat::PlayerId();
    if (nat::Invoke<int>(kPlayerDead, id) != 0) return true;
    if (nat::Invoke<int>(kPlayerArrested, id, 1) != 0) return true;
    if (player != 0 && nat::Invoke<int>(kEntityDead, player, 0) != 0) return true;
    return false;
}

bool Alive(int entity) {
    return entity != 0 && nat::Exists(entity) && nat::Invoke<int>(kEntityDead, entity, 0) == 0;
}

// A wreck, a burning engine, or one that is already smoking can be replaced by calling again.
bool WornOut(int vehicle) {
    if (vehicle == 0 || !nat::Exists(vehicle)) return false;
    if (!Alive(vehicle)) return true;
    return nat::Invoke<float>(kEngineHealth, vehicle) < 400.0f;
}

void LeaveWorn(int player, int slot) {
    const int vehicle = g_live[slot];
    if (!WornOut(vehicle) || nat::VehiclePedIsIn(player) != vehicle) return;
    // 16 warps the player out. The old vehicle is deleted only after they are outside.
    nat::Invoke<int>(kLeaveVehicle, player, vehicle, 16);
}

float FlatDistance(float ax, float ay, float bx, float by) {
    const float dx = ax - bx;
    const float dy = ay - by;
    return std::sqrt(dx * dx + dy * dy);
}

bool RoadClass(int klass) { return klass != 14 && klass != 15 && klass != 16 && klass != 21; }

int KindOf(int klass) {
    if (klass == 15 || klass == 16) return 1;
    if (klass == 14) return 2;
    return 0;
}

int SlotOf(int character, int kind) { return character * 3 + kind; }

unsigned int CrewModel() {
    if (g_mode == 1 || g_mode == 2) return names::Hash("s_m_y_pilot_01");
    return names::Hash("s_m_y_xmech_01");
}

bool NeedsCrew() { return true; }

const char* SavedText(int kind) {
    if (kind == 1) return "Aircraft saved";
    if (kind == 2) return "Boat saved";
    return "Default vehicle saved";
}

const char* MissingText(int kind) {
    if (kind == 1) return "No aircraft";
    if (kind == 2) return "No boat";
    return "No default vehicle";
}

const char* CallingText(int kind) {
    if (kind == 1) return "Calling your aircraft";
    if (kind == 2) return "Calling your boat";
    return "Calling your vehicle";
}

void ForgetModel(unsigned int model) {
    if (model != 0) nat::Invoke<int>(kModelNoLonger, model);
}

void DeleteHandle(int& handle) {
    if (handle == 0) return;
    if (nat::Exists(handle)) {
        int id = handle;
        nat::Invoke<int>(kDeleteEntity, &id);
    }
    handle = 0;
}

void ReleaseHandle(int& handle) {
    if (handle == 0) return;
    if (nat::Exists(handle)) {
        int id = handle;
        nat::Invoke<int>(kNoLonger, &id);
    }
    handle = 0;
}

void ForgetCar(int ped) {
    if (!nat::Exists(ped)) return;
    nat::Invoke<int>(kResetLastVehicle, ped);
    nat::Invoke<int>(kCombat, ped, 5, 0);
    nat::Invoke<int>(kCombat, ped, 17, 1);
    nat::Invoke<int>(kSeeing, ped, 0.0f);
    nat::Invoke<int>(kHearing, ped, 0.0f);
}

void DismissDriver() {
    if (g_driver == 0) return;
    if (nat::Exists(g_driver)) {
        ForgetCar(g_driver);
        nat::Invoke<int>(kKeepTask, g_driver, 1);
        nat::Invoke<int>(kBlocking, g_driver, 0);
        int id = g_driver;
        nat::Invoke<int>(kPedNoLonger, &id);
    }
    g_driver = 0;
}

void ClearBlip() {
    if (g_blip != 0) nat::RemoveBlip(g_blip);
}

void SolidHeli(bool solid) {
    if (g_active < 0) return;
    const int vehicle = g_live[g_active];
    if (vehicle == 0 || !nat::Exists(vehicle)) return;
    nat::Invoke<int>(kEntityCollision, vehicle, solid ? 1 : 0, 1);
}

void FreezeHeli(int vehicle, bool frozen) {
    if (vehicle == 0 || !nat::Exists(vehicle)) return;
    nat::Invoke<int>(kFreezeEntity, vehicle, frozen ? 1 : 0);
}

void StopDelivery(bool releaseDriver) {
    SolidHeli(true);
    if (g_active >= 0) {
        FreezeHeli(g_live[g_active], false);
        Tough(g_live[g_active], false);
    }
    Tough(g_driver, false);
    if (releaseDriver) ReleaseHandle(g_driver);
    else g_driver = 0;
    ClearBlip();
    g_phase = Phase::Idle;
    g_active = -1;
    g_driverTries = 0;
    g_spoke = false;
    g_landing = false;
    g_havePad = false;
    g_rescan = false;
    g_badUntil = 0;
    g_hoverOn = false;
    g_touchAt = 0;
    g_padBusy = false;
    g_bladeSince = 0;
}

std::string PlateOf(int vehicle) {
    const char* text = nat::Invoke<const char*>(kGetPlate, vehicle);
    if (!text) return {};
    std::string plate;
    for (int i = 0; text[i] != '\0' && i < 8; ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (c >= 32 && c < 127) plate.push_back(static_cast<char>(c));
    }
    return plate;
}

std::string StoredPlate(const std::string& plate) {
    std::string out;
    for (char c : plate) {
        if (c == ' ') out.push_back('~');
        else if (c == '~' || c == '\r' || c == '\n' || c == '=') continue;
        else out.push_back(c);
    }
    return out;
}

std::string LivePlate(const std::string& stored) {
    std::string out;
    for (char c : stored) out.push_back(c == '~' ? ' ' : c);
    if (out.size() > 8) out.resize(8);
    return out;
}

void Capture(Slot& slot, int vehicle) {
    slot = Slot();
    slot.used = true;
    slot.model = nat::Model(vehicle);
    slot.plate = PlateOf(vehicle);
    slot.plateIndex = nat::Invoke<int>(kGetPlateIndex, vehicle);
    nat::Invoke<int>(kGetColours, vehicle, &slot.color1, &slot.color2);
    nat::Invoke<int>(kGetExtraColours, vehicle, &slot.pearl, &slot.wheelColor);
    slot.wheelType = nat::Invoke<int>(kGetWheelType, vehicle);
    slot.tint = nat::Invoke<int>(kGetTint, vehicle);
    slot.livery = nat::Invoke<int>(kGetLivery, vehicle);
    slot.livery2 = nat::Invoke<int>(kGetLivery2, vehicle);
    nat::Invoke<int>(kGetInterior, vehicle, &slot.interior);
    nat::Invoke<int>(kGetDashboard, vehicle, &slot.dashboard);
    slot.xenon = nat::Invoke<int>(kGetXenon, vehicle);
    slot.canBurst = nat::Invoke<int>(kTyresBurst, vehicle) != 0 ? 1 : 0;
    slot.customPrimary = nat::Invoke<int>(kPrimaryCustom, vehicle) != 0;
    slot.customSecondary = nat::Invoke<int>(kSecondaryCustom, vehicle) != 0;
    if (slot.customPrimary) nat::Invoke<int>(kGetPrimaryRgb, vehicle, &slot.pr, &slot.pg, &slot.pb);
    if (slot.customSecondary) nat::Invoke<int>(kGetSecondaryRgb, vehicle, &slot.sr, &slot.sg, &slot.sb);
    nat::Invoke<int>(kGetNeon, vehicle, &slot.neonR, &slot.neonG, &slot.neonB);
    nat::Invoke<int>(kGetSmoke, vehicle, &slot.smokeR, &slot.smokeG, &slot.smokeB);
    slot.wheelCustom = nat::Invoke<int>(kModVariation, vehicle, 23) != 0;
    for (int i = 0; i < 4; ++i) {
        if (nat::Invoke<int>(kNeonOn, vehicle, i) != 0) slot.neon |= 1 << i;
    }
    for (int type = 17; type <= 22; ++type) {
        if (nat::Invoke<int>(kToggleOn, vehicle, type) != 0) slot.toggles |= 1 << (type - 17);
    }
    for (int extra = 1; extra <= 14; ++extra) {
        if (nat::Invoke<int>(kExtraOn, vehicle, extra) != 0) slot.extras |= 1 << extra;
    }
    for (int mod = 0; mod < kModCount; ++mod) slot.mods[mod] = nat::Invoke<int>(kGetMod, vehicle, mod);
}

void ApplyMods(int vehicle, const Slot& slot) {
    nat::Invoke<int>(kModKit, vehicle, 0);
    nat::Invoke<int>(kSetColours, vehicle, slot.color1, slot.color2);
    nat::Invoke<int>(kSetExtraColours, vehicle, slot.pearl, slot.wheelColor);
    if (slot.customPrimary) nat::Invoke<int>(kSetPrimaryRgb, vehicle, slot.pr, slot.pg, slot.pb);
    if (slot.customSecondary) nat::Invoke<int>(kSetSecondaryRgb, vehicle, slot.sr, slot.sg, slot.sb);
    if (slot.interior >= 0) nat::Invoke<int>(kSetInterior, vehicle, slot.interior);
    if (slot.dashboard >= 0) nat::Invoke<int>(kSetDashboard, vehicle, slot.dashboard);
    nat::Invoke<int>(kSetWheelType, vehicle, slot.wheelType);
    for (int mod = 0; mod < kModCount; ++mod) {
        if (slot.mods[mod] < 0) continue;
        const int custom = (mod == 23 && slot.wheelCustom) ? 1 : 0;
        nat::Invoke<int>(kSetMod, vehicle, mod, slot.mods[mod], custom);
    }
    nat::Invoke<int>(kSetWheelType, vehicle, slot.wheelType);
    if (slot.mods[23] >= 0) nat::Invoke<int>(kSetMod, vehicle, 23, slot.mods[23], slot.wheelCustom ? 1 : 0);
    for (int type = 17; type <= 22; ++type) {
        const int on = (slot.toggles & (1 << (type - 17))) != 0 ? 1 : 0;
        nat::Invoke<int>(kToggleMod, vehicle, type, on);
    }
    if (slot.xenon >= 0) nat::Invoke<int>(kSetXenon, vehicle, slot.xenon);
    for (int i = 0; i < 4; ++i) {
        nat::Invoke<int>(kSetNeon, vehicle, i, (slot.neon & (1 << i)) != 0 ? 1 : 0);
    }
    if (slot.neon != 0) nat::Invoke<int>(kSetNeonColour, vehicle, slot.neonR, slot.neonG, slot.neonB);
    nat::Invoke<int>(kSetSmoke, vehicle, slot.smokeR, slot.smokeG, slot.smokeB);
    for (int extra = 1; extra <= 14; ++extra) {
        const int disable = (slot.extras & (1 << extra)) != 0 ? 0 : 1;
        nat::Invoke<int>(kSetExtra, vehicle, extra, disable);
    }
    if (slot.livery >= 0) nat::Invoke<int>(kSetLivery, vehicle, slot.livery);
    if (slot.livery2 >= 0) nat::Invoke<int>(kSetLivery2, vehicle, slot.livery2);
    const std::string plate = LivePlate(slot.plate);
    if (!plate.empty()) nat::Invoke<int>(kSetPlate, vehicle, plate.c_str());
    nat::Invoke<int>(kSetPlateIndex, vehicle, slot.plateIndex);
    nat::Invoke<int>(kSetTint, vehicle, slot.tint);
    if (slot.canBurst >= 0) nat::Invoke<int>(kSetTyresBurst, vehicle, slot.canBurst);
}

void ApplyLook(int vehicle, const Slot& slot) {
    nat::Invoke<int>(kMissionEntity, vehicle, 1, 1);
    ApplyMods(vehicle, slot);
    nat::Invoke<int>(kFixed, vehicle);
    nat::Invoke<int>(kOwned, vehicle, 1);
    nat::Invoke<int>(kStolen, vehicle, 0);
    nat::Invoke<int>(kWanted, vehicle, 0);
    nat::Invoke<int>(kDoors, vehicle, 1);
    nat::Invoke<int>(kEngineOn, vehicle, 1, 1, 0);
}

void MarkOwned(int vehicle) {
    nat::Invoke<int>(kMissionEntity, vehicle, 1, 1);
    nat::Invoke<int>(kOwned, vehicle, 1);
    nat::Invoke<int>(kStolen, vehicle, 0);
    nat::Invoke<int>(kWanted, vehicle, 0);
}

bool WriteFile() {
    if (g_directory.empty()) return false;
    std::filesystem::path path(g_directory);
    path /= L"ObjectLabel.garage.txt";
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << "version=1\r\n";
    for (int i = 0; i < kSlotCount; ++i) {
        const Slot& slot = g_slots[i];
        out << "[" << kSections[i] << "]\r\n";
        if (!slot.used || slot.model == 0) continue;
        out << "model=" << slot.model << "\r\n";
        out << "plate=" << StoredPlate(slot.plate) << "\r\n";
        out << "plate_index=" << slot.plateIndex << "\r\n";
        out << "colors=" << slot.color1 << "," << slot.color2 << "," << slot.pearl << "," << slot.wheelColor
            << "\r\n";
        out << "wheel_type=" << slot.wheelType << "\r\n";
        out << "tint=" << slot.tint << "\r\n";
        out << "livery=" << slot.livery << "\r\n";
        out << "livery2=" << slot.livery2 << "\r\n";
        out << "interior=" << slot.interior << "\r\n";
        out << "dashboard=" << slot.dashboard << "\r\n";
        out << "xenon=" << slot.xenon << "\r\n";
        out << "burst=" << slot.canBurst << "\r\n";
        out << "primary_custom=" << (slot.customPrimary ? 1 : 0) << "\r\n";
        out << "primary_rgb=" << slot.pr << "," << slot.pg << "," << slot.pb << "\r\n";
        out << "secondary_custom=" << (slot.customSecondary ? 1 : 0) << "\r\n";
        out << "secondary_rgb=" << slot.sr << "," << slot.sg << "," << slot.sb << "\r\n";
        out << "neon=" << slot.neon << "," << slot.neonR << "," << slot.neonG << "," << slot.neonB << "\r\n";
        out << "smoke=" << slot.smokeR << "," << slot.smokeG << "," << slot.smokeB << "\r\n";
        out << "wheel_custom=" << (slot.wheelCustom ? 1 : 0) << "\r\n";
        out << "toggles=" << slot.toggles << "\r\n";
        out << "extras=" << slot.extras << "\r\n";
        out << "mods=";
        for (int mod = 0; mod < kModCount; ++mod) {
            if (mod) out << ",";
            out << slot.mods[mod];
        }
        out << "\r\n";
    }
    return true;
}

void ReadInts(const std::string& text, int* dest, int cap) {
    int index = 0;
    std::string cur;
    auto push = [&]() {
        if (index < cap && !cur.empty()) dest[index++] = std::atoi(cur.c_str());
        cur.clear();
    };
    for (char c : text) {
        if (c == ',') push();
        else cur.push_back(c);
    }
    push();
}

void ApplyField(Slot& slot, const std::string& key, const std::string& value) {
    if (key == "model") {
        slot.model = static_cast<unsigned int>(std::strtoul(value.c_str(), nullptr, 10));
        slot.used = slot.model != 0;
    } else if (key == "plate") {
        slot.plate = LivePlate(value);
    } else if (key == "plate_index") {
        slot.plateIndex = std::atoi(value.c_str());
    } else if (key == "colors") {
        int vals[4] = {};
        ReadInts(value, vals, 4);
        slot.color1 = vals[0];
        slot.color2 = vals[1];
        slot.pearl = vals[2];
        slot.wheelColor = vals[3];
    } else if (key == "wheel_type") {
        slot.wheelType = std::atoi(value.c_str());
    } else if (key == "tint") {
        slot.tint = std::atoi(value.c_str());
    } else if (key == "livery") {
        slot.livery = std::atoi(value.c_str());
    } else if (key == "livery2") {
        slot.livery2 = std::atoi(value.c_str());
    } else if (key == "interior") {
        slot.interior = std::atoi(value.c_str());
    } else if (key == "dashboard") {
        slot.dashboard = std::atoi(value.c_str());
    } else if (key == "xenon") {
        slot.xenon = std::atoi(value.c_str());
    } else if (key == "burst") {
        slot.canBurst = std::atoi(value.c_str());
    } else if (key == "primary_custom") {
        slot.customPrimary = std::atoi(value.c_str()) != 0;
    } else if (key == "primary_rgb") {
        int vals[3] = {};
        ReadInts(value, vals, 3);
        slot.pr = vals[0];
        slot.pg = vals[1];
        slot.pb = vals[2];
    } else if (key == "secondary_custom") {
        slot.customSecondary = std::atoi(value.c_str()) != 0;
    } else if (key == "secondary_rgb") {
        int vals[3] = {};
        ReadInts(value, vals, 3);
        slot.sr = vals[0];
        slot.sg = vals[1];
        slot.sb = vals[2];
    } else if (key == "neon") {
        int vals[4] = {};
        ReadInts(value, vals, 4);
        slot.neon = vals[0];
        slot.neonR = vals[1];
        slot.neonG = vals[2];
        slot.neonB = vals[3];
    } else if (key == "smoke") {
        int vals[3] = {255, 255, 255};
        ReadInts(value, vals, 3);
        slot.smokeR = vals[0];
        slot.smokeG = vals[1];
        slot.smokeB = vals[2];
    } else if (key == "wheel_custom") {
        slot.wheelCustom = std::atoi(value.c_str()) != 0;
    } else if (key == "toggles") {
        slot.toggles = std::atoi(value.c_str());
    } else if (key == "extras") {
        slot.extras = std::atoi(value.c_str());
    } else if (key == "mods") {
        ReadInts(value, slot.mods, kModCount);
    }
}

void ReadFile() {
    for (int i = 0; i < kSlotCount; ++i) g_slots[i] = Slot();
    if (g_directory.empty()) return;
    std::filesystem::path path(g_directory);
    path /= L"ObjectLabel.garage.txt";
    std::ifstream in(path);
    if (!in) return;
    int slot = -1;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() >= 3 && line.front() == '[' && line.back() == ']') {
            slot = -1;
            const std::string name = line.substr(1, line.size() - 2);
            for (int i = 0; i < kSlotCount; ++i) {
                if (name == kSections[i]) slot = i;
            }
            continue;
        }
        if (slot >= 0) {
            const auto cut = line.find('=');
            if (cut == std::string::npos) continue;
            ApplyField(g_slots[slot], line.substr(0, cut), line.substr(cut + 1));
        }
    }
}

bool OurCar(int slot, int handle) {
    if (slot < 0 || !g_slots[slot].used || handle == 0 || !nat::Exists(handle)) return false;
    return nat::Model(handle) == g_slots[slot].model;
}

void ForgetStale(int slot) {
    if (g_live[slot] == 0) return;
    if (!nat::Exists(g_live[slot]) || nat::Model(g_live[slot]) != g_slots[slot].model) g_live[slot] = 0;
}

void AttachBlip(int vehicle) {
    ClearBlip();
    g_blip = nat::AddBlipForEntity(vehicle);
    if (g_blip == 0) return;
    int sprite = 225;
    int colour = 3;
    const char* label = "Your Vehicle";
    if (g_mode == 1) {
        sprite = 64;
        colour = 0;
        label = "Your Aircraft";
    } else if (g_mode == 2) {
        sprite = 427;
        colour = 3;
        label = "Your Boat";
    }
    nat::BlipSprite(g_blip, sprite);
    nat::BlipColour(g_blip, colour);
    nat::BlipScale(g_blip, 0.9f);
    nat::Invoke<int>(kBlipDisplay, g_blip, 2);
    nat::Invoke<int>(kBlipShort, g_blip, 0);
    nat::BlipName(g_blip, label);
}

bool RoadNodeAt(float x, float y, float z, ScrVec& spot, float& heading) {
    return nat::Invoke<int>(kRoadNode, x, y, z, &spot, &heading, 1, 3.0f, 0) != 0;
}

// The closest node to a point above a freeway is often the street underneath.
// Keep the deck or the mountain road the caller is actually standing on.
bool LevelNode(float x, float y, float z, ScrVec& spot, float& heading) {
    if (!RoadNodeAt(x, y, z, spot, heading)) return false;
    return std::fabs(spot.z - z) <= 8.0f;
}

bool SeenFromCamera(float x, float y, float z) {
    const ScrVec cam = nat::CamCoord();
    const ScrVec rot = nat::Invoke<ScrVec>(kCamRot, 2);
    const float yaw = rot.z * 0.017453293f;
    const float pitch = rot.x * 0.017453293f;
    const float fx = -std::sin(yaw) * std::cos(pitch);
    const float fy = std::cos(yaw) * std::cos(pitch);
    const float fz = std::sin(pitch);
    const float dx = x - cam.x;
    const float dy = y - cam.y;
    const float dz = z - cam.z;
    const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 1.0f) return true;
    if ((dx * fx + dy * fy + dz * fz) / len < 0.45f) return false;
    float sx = 0.0f;
    float sy = 0.0f;
    if (!nat::WorldToScreen(x, y, z + 0.8f, &sx, &sy)) return false;
    return sx > -0.02f && sx < 1.02f && sy > -0.02f && sy < 1.02f;
}

bool RoadSpotOpen(const ScrVec& node, float heading);

bool FindRoad(float px, float py, float pz, ScrVec& spot, float& heading) {
    const float steps[2] = {100.0f, 140.0f};
    bool found = false;
    float best = 0.0f;
    for (float step : steps) {
        const float samples[4][2] = {{step, 0.0f}, {-step, 0.0f}, {0.0f, step}, {0.0f, -step}};
        for (int i = 0; i < 4; ++i) {
            ScrVec node{};
            float nodeHeading = 0.0f;
            const int ok = nat::Invoke<int>(kRoadNode, px + samples[i][0], py + samples[i][1], pz, &node, &nodeHeading,
                                            1, 3.0f, 0);
            if (ok == 0) continue;
            const float gap = FlatDistance(px, py, node.x, node.y);
            if (gap < 80.0f || gap > 160.0f || std::fabs(node.z - pz) > 8.0f) continue;
            if (SeenFromCamera(node.x, node.y, node.z) || !RoadSpotOpen(node, nodeHeading)) continue;
            const float score = std::fabs(gap - 110.0f);
            if (!found || score < best) {
                found = true;
                best = score;
                spot = node;
                heading = nodeHeading;
            }
        }
    }
    return found;
}

bool FaceToward(float px, float py, const ScrVec& node, float nodeHeading, float& heading) {
    const float yaw = nodeHeading * 0.017453293f;
    const float rx = -std::sin(yaw);
    const float ry = std::cos(yaw);
    const float toward = rx * (px - node.x) + ry * (py - node.y);
    heading = toward >= 0.0f ? nodeHeading : nodeHeading + 180.0f;
    return true;
}

// Far enough to be outside the camera, still on the caller's own deck.
bool RoadAhead(float px, float py, float pz, ScrVec& spot, float& heading) {
    ScrVec here{};
    float hereHeading = 0.0f;
    if (!LevelNode(px, py, pz, here, hereHeading)) return false;
    bool found = false;
    float best = 0.0f;
    const float steps[4] = {80.0f, 110.0f, 140.0f, 170.0f};
    for (int dir = 0; dir < 2; ++dir) {
        const float sign = dir == 0 ? 1.0f : -1.0f;
        const float yaw = hereHeading * 0.017453293f;
        const float fx = -std::sin(yaw) * sign;
        const float fy = std::cos(yaw) * sign;
        float lastZ = here.z;
        for (float step : steps) {
            ScrVec node{};
            float nodeHeading = 0.0f;
            if (!RoadNodeAt(here.x + fx * step, here.y + fy * step, lastZ, node, nodeHeading)) break;
            if (std::fabs(node.z - lastZ) > 12.0f || std::fabs(node.z - pz) > 12.0f) break;
            lastZ = node.z;
            const float gap = FlatDistance(px, py, node.x, node.y);
            if (gap < 80.0f || gap > 180.0f) continue;
            if (SeenFromCamera(node.x, node.y, node.z) || !RoadSpotOpen(node, nodeHeading)) continue;
            const float score = std::fabs(gap - 120.0f);
            if (found && score >= best) continue;
            found = true;
            best = score;
            spot = node;
            FaceToward(px, py, node, nodeHeading, heading);
        }
    }
    return found;
}

bool KeptGuid(int entity) {
    if (entity == 0) return true;
    if (entity == g_driver || entity == nat::PlayerPedId()) return true;
    for (int slot : g_live) {
        if (entity == slot) return true;
    }
    return false;
}

nat::ProbeHit SightProbe(float x1, float y1, float z1, float x2, float y2, float z2, int ignore, int flags,
                         int options) {
    nat::ProbeHit hit = nat::Probe(x1, y1, z1, x2, y2, z2, ignore, flags, options);
    if (!KeptGuid(hit.entity) && hit.entity != ignore) nat::ReleaseGuid(hit.entity);
    hit.entity = 0;
    return hit;
}

// Unlike the label sight test, solid glass and see-through fences block delivery.
bool ClearPath(float x, float y, float z, float tx, float ty, float tz) {
    const auto ray = SightProbe(x, y, z, tx, ty, tz, g_live[g_active], kLandingProbe, 4);
    return ray.complete && !ray.hit;
}

// A spawn node sitting in traffic or against a wall is how the delivery car appears already crashed.
bool RoadSpotOpen(const ScrVec& node, float heading) {
    int handles[256];
    const int count = shv::WorldGetAllVehicles(handles, 256);
    for (int i = 0; i < count && i < 256; ++i) {
        const int id = handles[i];
        if (!id || id == g_live[g_active] || !nat::Exists(id)) continue;
        const ScrVec pos = nat::Coords(id);
        if (std::fabs(pos.z - node.z) < 4.0f && FlatDistance(pos.x, pos.y, node.x, node.y) < 7.0f) return false;
    }
    const float yaw = heading * 0.017453293f;
    const float fx = -std::sin(yaw);
    const float fy = std::cos(yaw);
    return ClearPath(node.x - fx * 3.5f, node.y - fy * 3.5f, node.z + 0.7f, node.x + fx * 4.5f,
                     node.y + fy * 4.5f, node.z + 0.7f);
}

bool OpenWater(float x, float y, float level, ScrVec& spot) {
    float surface = 0.0f;
    if (!nat::Invoke<int>(kWaterLevel, x, y, level + 4.0f, &surface) || std::fabs(surface - level) > 4.0f)
        return false;
    // The water plane can extend under a pier, sand or a quay.
    if (!ClearPath(x, y, surface + 4.0f, x, y, surface - 1.5f)) return false;
    spot.x = x;
    spot.y = y;
    spot.z = surface;
    return true;
}

bool FindWater(const ScrVec& who, ScrVec& spot) {
    ScrVec lower{}, upper{};
    nat::ModelDimensions(g_slots[g_active].model, &lower, &upper);
    const float berth = std::max(8.0f, (upper.y - lower.y) * 0.5f + 3.0f);
    const float samples[9][2] = {{0.0f, 0.0f},  {80.0f, 0.0f},  {-80.0f, 0.0f}, {0.0f, 80.0f}, {0.0f, -80.0f},
                                 {160.0f, 0.0f}, {-160.0f, 0.0f}, {0.0f, 160.0f}, {0.0f, -160.0f}};
    bool found = false;
    float best = 0.0f;
    for (int i = 0; i < 9; ++i) {
        ScrVec node{};
        float nodeHeading = 0.0f;
        const int ok = nat::Invoke<int>(kRoadNode, who.x + samples[i][0], who.y + samples[i][1], who.z, &node, &nodeHeading,
                                        3, 3.0f, 0);
        if (ok == 0) continue;
        const float gap = FlatDistance(who.x, who.y, node.x, node.y);
        if (gap < berth || gap > 240.0f || (found && gap >= best)) continue;
        if (!OpenWater(node.x, node.y, node.z, spot)) continue;
        found = true;
        best = gap;
    }
    // Sparse boat paths can miss a perfectly navigable beach. Probe the
    // actual water in that case rather than treating a land node as a berth.
    for (float radius : {berth + 4.0f, berth + 18.0f, berth + 36.0f}) {
        if (found && best <= radius) break;
        for (int i = 0; i < 12; ++i) {
            const float angle = i * 0.52359878f;
            const float x = who.x + radius * std::cos(angle);
            const float y = who.y + radius * std::sin(angle);
            float level = 0.0f;
            if (!nat::Invoke<int>(kWaterLevel, x, y, who.z + 3.0f, &level) || std::fabs(who.z - level) > 10.0f)
                continue;
            if (!OpenWater(x, y, level, spot)) continue;
            best = radius;
            found = true;
            break;
        }
    }
    if (!found) return false;
    // Follow the navigable channel toward the caller, stopping before the bank.
    const float dx = (who.x - spot.x) / best;
    const float dy = (who.y - spot.y) / best;
    for (float remaining = best; remaining > berth + 6.0f; remaining -= 6.0f) {
        ScrVec next{};
        if (!OpenWater(spot.x + dx * 6.0f, spot.y + dy * 6.0f, spot.z, next) ||
            !ClearPath(spot.x, spot.y, spot.z + 0.6f, next.x, next.y, next.z + 0.6f)) break;
        spot = next;
    }
    return true;
}

bool BoatLaunch(const ScrVec& who, const ScrVec& spot, ScrVec& launch, float& heading) {
    const float away = std::atan2(spot.y - who.y, spot.x - who.x);
    for (float distance : {85.0f, 55.0f, 32.0f}) {
        for (int side : {0, 1, -1, 2, -2, 3, -3, 4}) {
            const float angle = away + side * 0.78539816f;
            const float dx = std::cos(angle) * distance;
            const float dy = std::sin(angle) * distance;
            if (FlatDistance(spot.x + dx, spot.y + dy, who.x, who.y) < 30.0f) continue;
            ScrVec mid{};
            if (!OpenWater(spot.x + dx, spot.y + dy, spot.z, launch) ||
                !OpenWater(spot.x + dx * 0.5f, spot.y + dy * 0.5f, spot.z, mid) ||
                !ClearPath(launch.x, launch.y, launch.z + 0.6f, spot.x, spot.y, spot.z + 0.6f)) continue;
            heading = std::atan2(dx, -dy) * 57.2957795f;
            return true;
        }
    }
    return false;
}

struct PadSearch {
    ScrVec origin{};
    ScrVec best{};
    ScrVec road{};
    float floor = 0.0f;
    float heading = 0.0f;
    float score = 1000.0f; // Closest accepted pad, in meters.
    int sample = 0;
    bool active = false;
    bool haveRoad = false;
};

PadSearch g_search;
float g_rotor = 9.0f;
float g_searchAngle = 0.0f;

// Use the surface under the caller's feet, not the highest surface at their XY.
// On a roof this is the roof itself; under a bridge it is still the street.
bool FloorBelow(const ScrVec& who, int player, float& floor) {
    const auto hit = SightProbe(who.x, who.y, who.z + 0.3f, who.x, who.y, who.z - 5.0f, player,
                                nat::kProbeMapAndObjects, 4);
    if (!hit.complete || !hit.hit) return false;
    floor = hit.z;
    return true;
}

bool SurfaceNear(float x, float y, float floor, float maxDelta, float& z) {
    nat::Invoke<int>(kRequestCollision, x, y, floor);
    // Stay near the caller's own slope. A ray from high above hits a palm crown
    // or the next ridge before the ground the helicopter can actually use.
    // Start just above this floor. A higher start hits the villa roof first.
    const auto hit =
        SightProbe(x, y, floor + 2.0f, x, y, floor - maxDelta - 4.0f, g_live[g_active], kLandingProbe, 4);
    if (!hit.complete || !hit.hit || std::fabs(hit.z - floor) > maxDelta) return false;
    z = hit.z;
    return true;
}

// The whole rotor disk. One blocked direction is a blade strike, not a near miss.
bool RotorDisk(float x, float y, float z) {
    const float reach = std::max(8.5f, g_rotor);
    for (int dir = 0; dir < 8; ++dir) {
        const float angle = dir * 0.78539816f;
        if (!ClearPath(x, y, z, x + std::cos(angle) * reach, y + std::sin(angle) * reach, z)) return false;
    }
    return true;
}

// Open air from the skids up through the descent, out to the blade tips.
bool ShaftClear(float x, float y, float z) {
    if (!ClearPath(x, y, z + 2.0f, x, y, z + 28.0f)) return false;
    const float heights[] = {3.5f, 9.0f, 16.0f, 24.0f};
    for (float height : heights) {
        if (!RotorDisk(x, y, z + height)) return false;
    }
    return true;
}

// Cars or pedestrians may enter a previously empty patch between two rays.
bool PadOccupied(float x, float y, float z) {
    int handles[512];
    for (int pool = 0; pool < 2; ++pool) {
        const int count = pool == 0 ? shv::WorldGetAllVehicles(handles, 512) : shv::WorldGetAllPeds(handles, 512);
        for (int i = 0; i < count && i < 512; ++i) {
            const int id = handles[i];
            if (!id || id == g_live[g_active] || id == g_driver || !nat::Exists(id)) continue;
            const ScrVec pos = nat::Coords(id);
            if (std::fabs(pos.z - z) < 5.0f && FlatDistance(pos.x, pos.y, x, y) < g_rotor + (pool ? 0.0f : 2.5f))
                return true;
        }
    }
    return false;
}

void ConsiderPad(float x, float y, float z) {
    const float gap = FlatDistance(g_search.origin.x, g_search.origin.y, x, y);
    if (gap < 8.0f || gap > 64.0f || gap >= g_search.score) return;
    if (GetTickCount64() < g_badUntil && FlatDistance(x, y, g_badX, g_badY) < 8.0f) return;
    if (std::fabs(z - g_search.floor) > 6.0f) return;
    float water = 0.0f;
    if (nat::Invoke<int>(kWaterLevel, x, y, z + 1.0f, &water) && water > z - 0.3f) return;
    if (!ShaftClear(x, y, z) || PadOccupied(x, y, z)) return;
    g_search.best.x = x;
    g_search.best.y = y;
    g_search.best.z = z;
    g_search.score = gap;
}

// One road node or one ring point. The scan keeps every clear pad and remembers the closest.
void SamplePad(int index) {
    constexpr float roadSteps[] = {12.0f, 20.0f, 30.0f, 42.0f, 56.0f};
    constexpr int roadCount = 10;
    if (index < roadCount) {
        if (!g_search.haveRoad) return;
        const float step = roadSteps[index / 2];
        const float sign = (index % 2) == 0 ? 1.0f : -1.0f;
        const float yaw = g_search.heading * 0.017453293f;
        const float x = g_search.road.x - std::sin(yaw) * sign * step;
        const float y = g_search.road.y + std::cos(yaw) * sign * step;
        ScrVec node{};
        float nodeHeading = 0.0f;
        if (!RoadNodeAt(x, y, g_search.road.z, node, nodeHeading)) return;
        if (std::fabs(node.z - g_search.floor) > 6.0f) return;
        ConsiderPad(node.x, node.y, node.z);
        return;
    }
    constexpr float radii[] = {12.0f, 20.0f, 32.0f, 46.0f};
    constexpr int directions = 8;
    const int ring = index - roadCount;
    const float radius = radii[ring / directions];
    const float angle = g_searchAngle + (ring % directions) * 0.78539816f;
    const float x = g_search.origin.x + std::cos(angle) * radius;
    const float y = g_search.origin.y + std::sin(angle) * radius;
    float ground = 0.0f;
    if (!SurfaceNear(x, y, g_search.floor, 6.0f, ground)) return;
    ConsiderPad(x, y, ground);
}

// Collect every pad the helicopter can descend into, then keep the one nearest the caller.
bool FindLanding(int player, const ScrVec& who, ScrVec& spot) {
    constexpr int roadCount = 10;
    constexpr int ringCount = 32;
    constexpr int total = roadCount + ringCount;
    if (!g_search.active) {
        g_search = {};
        g_search.origin = who;
        g_search.score = 1000.0f;
        if (!FloorBelow(who, player, g_search.floor)) return false;
        ScrVec road{};
        float heading = 0.0f;
        g_search.haveRoad = LevelNode(who.x, who.y, g_search.floor, road, heading) ||
                            LevelNode(who.x, who.y, who.z, road, heading);
        g_search.road = road;
        g_search.heading = heading;
        g_search.active = true;
        g_searchAngle = std::fmod(g_searchAngle + 0.17f, 6.2831853f);
    }
    // A few candidates per frame. Each one probes the descent column.
    if (g_search.sample < total) SamplePad(g_search.sample++);
    if (g_search.sample < total) return false;
    g_search.active = false;
    if (g_search.score >= 500.0f) return false;
    spot = g_search.best;
    return true;
}

void RememberPad(float x, float y, float z) {
    g_padX = x;
    g_padY = y;
    g_padZ = z;
    g_havePad = true;
}

// Probe from the sky downward. A ray that starts inside a ridge reports no hit
// and looks like open air, which is how the helicopter ended up buried.
bool GroundFromSky(float x, float y, float hintZ, float& surface) {
    const float top = hintZ + 420.0f;
    nat::Invoke<int>(kRequestCollision, x, y, hintZ);
    const auto hit = SightProbe(x, y, top, x, y, hintZ - 80.0f, g_live[g_active], kLandingProbe, 4);
    if (!hit.complete || !hit.hit || hit.z > top - 25.0f) return false;
    surface = hit.z;
    return true;
}

bool SeenFrom(const ScrVec& who, float x, float y, float z) {
    const auto ray = SightProbe(who.x, who.y, who.z + 1.7f, x, y, z, g_live[g_active], kLandingProbe, 4);
    if (!ray.complete) return false;
    if (!ray.hit) return true;
    // The ray ends on the helicopter itself. That still counts as seeing it.
    return FlatDistance(ray.x, ray.y, x, y) < 14.0f && std::fabs(ray.z - z) < 14.0f;
}

bool OpenHover(float x, float y, float floorZ, float& hover) {
    float surface = 0.0f;
    if (!GroundFromSky(x, y, floorZ, surface)) return false;
    hover = std::max(surface + 48.0f, floorZ + 52.0f);
    return ClearPath(x, y, surface + 12.0f, x, y, hover);
}

// A spot the caller sees by looking up: just ahead, otherwise around them.
bool PickHover(const ScrVec& pos, float facing, float& x, float& y, float& z, float& heading) {
    const float yaw0 = facing * 0.017453293f;
    for (int i = 0; i < 9; ++i) {
        const float turn = i == 0 ? 0.0f : (i - 1) * 0.78539816f;
        const float dist = i == 0 ? 26.0f : 46.0f;
        const float yaw = yaw0 + turn;
        const float px = pos.x + std::sin(yaw) * dist;
        const float py = pos.y - std::cos(yaw) * dist;
        float hover = 0.0f;
        if (!OpenHover(px, py, pos.z, hover)) continue;
        for (float extra = 0.0f; extra <= 120.0f; extra += 20.0f) {
            const float hz = hover + extra;
            if (extra > 0.0f && !ClearPath(px, py, hover, px, py, hz)) break;
            if (!SeenFrom(pos, px, py, hz)) continue;
            x = px;
            y = py;
            z = hz;
            heading = facing + (i == 0 ? 0.0f : (i - 1) * 45.0f);
            return true;
        }
    }
    return false;
}

void PutInSky(int vehicle, float x, float y, float z, float heading) {
    // keepTasks, keepIK, doWarp. No warp: this is one step of a continuous descent,
    // and a warp is what slams the skids down once they are near the ground.
    nat::Call(kSetCoordsExact, vehicle, x, y, z, 1, 1, 0);
    nat::Invoke<int>(kSetHeading, vehicle, heading);
    nat::Invoke<int>(kForwardSpeed, vehicle, 0.0f);
    nat::Invoke<int>(kSetVelocity, vehicle, 0.0f, 0.0f, 0.0f);
    nat::Invoke<int>(kEngineOn, vehicle, 1, 1, 0);
    nat::Invoke<int>(kHeliBlades, vehicle);
}

// Out past the caller's view, high enough to clear the ground there, so it flies in.
bool FarSpawn(const ScrVec& pos, float facing, float& x, float& y, float& z, float& heading) {
    bool found = false;
    for (int pass = 0; pass < 2 && !found; ++pass) {
        for (int i = 0; i < 8; ++i) {
            // Start behind the caller; the second pass accepts any direction.
            const float bearing = facing + 180.0f + (i % 2 == 0 ? 1.0f : -1.0f) * ((i + 1) / 2) * 45.0f;
            const float yaw = bearing * 0.017453293f;
            const float px = pos.x - std::sin(yaw) * 300.0f;
            const float py = pos.y + std::cos(yaw) * 300.0f;
            float surface = pos.z;
            const bool known = GroundFromSky(px, py, pos.z, surface);
            const float pz = std::max(pos.z + 90.0f, known ? surface + 60.0f : pos.z + 110.0f);
            if (pass == 0 && SeenFromCamera(px, py, pz)) continue;
            x = px;
            y = py;
            z = pz;
            heading = std::atan2(-(pos.x - px), pos.y - py) * 57.2957795f;
            found = true;
            break;
        }
    }
    return found;
}

void CruiseAircraft(int player) {
    if (g_active < 0 || !Alive(g_driver) || !Alive(g_live[g_active])) return;
    const ScrVec pos = nat::Coords(player);
    const int vehicle = g_live[g_active];
    const int klass = nat::Invoke<int>(kClassFromModel, g_slots[g_active].model);
    if (klass == 16) {
        nat::Call(kPlaneMission, g_driver, vehicle, 0, 0, pos.x, pos.y, pos.z + 40.0f, 4, 65.0f, 0.0f,
                  nat::Invoke<float>(kGetHeading, vehicle), 90.0f, 40.0f);
    } else {
        // Height -1 keeps the Z we pass. A minimum height above terrain makes the
        // helicopter dive into the next ridge while the blip stays on the minimap.
        const ScrVec craft = nat::Coords(vehicle);
        float surface = pos.z;
        GroundFromSky(pos.x, pos.y, pos.z, surface);
        float z = std::max(craft.z, pos.z + 60.0f);
        if (surface > pos.z - 5.0f && surface < pos.z + 35.0f) z = std::max(z, surface + 45.0f);
        nat::Call(kHeliMission, g_driver, vehicle, 0, 0, pos.x, pos.y, z, 4, 30.0f, 14.0f,
                  nat::Invoke<float>(kGetHeading, vehicle), -1, -1, 40.0f, 0);
    }
    g_landing = false;
    g_retaskAt = GetTickCount64();
}

void OrderAircraft(bool land) {
    if (!g_havePad || g_active < 0 || !Alive(g_driver) || !Alive(g_live[g_active])) return;
    const int vehicle = g_live[g_active];
    const float heading = nat::Invoke<float>(kGetHeading, vehicle);
    const int klass = nat::Invoke<int>(kClassFromModel, g_slots[g_active].model);
    if (klass == 16) {
        nat::Call(kPlaneMission, g_driver, vehicle, 0, 0, g_padX, g_padY, g_padZ + (land ? 6.0f : 55.0f), 4,
                  land ? 28.0f : 60.0f, 0.0f, heading, land ? 55.0f : 90.0f, land ? 24.0f : 45.0f);
    } else if (!land) {
        const ScrVec craft = nat::Coords(vehicle);
        const float gap = FlatDistance(craft.x, craft.y, g_padX, g_padY);
        float surface = g_padZ;
        GroundFromSky(g_padX, g_padY, std::max(g_padZ, craft.z), surface);
        // Stay level at the height the caller can already see. Descend only once overhead.
        float z = std::max(g_padZ + 40.0f, surface + 30.0f);
        if (craft.z > g_padZ + 28.0f) z = std::max(z, craft.z);
        if (gap > 18.0f && !ClearPath(craft.x, craft.y, craft.z, g_padX, g_padY, z)) {
            nat::Call(kHeliMission, g_driver, vehicle, 0, 0, craft.x, craft.y, craft.z + 30.0f, 4,
                      22.0f, 6.0f, heading, -1, -1, 20.0f, 0);
        } else {
            nat::Call(kHeliMission, g_driver, vehicle, 0, 0, g_padX, g_padY, z, 4,
                      gap > 40.0f ? 32.0f : 18.0f, 10.0f, heading, -1, -1, 24.0f, 0);
        }
    } else {
        // Mission 20 is a vertical landing. Come down steadily, and flare only at the end.
        nat::Invoke<int>(kHeliBlades, vehicle);
        nat::Call(kHeliMission, g_driver, vehicle, 0, 0, g_padX, g_padY, g_padZ, 20, 14.0f, 3.0f, heading, 4, 0,
                  5.0f, 32);
    }
    g_landing = land;
    g_retaskAt = GetTickCount64();
}

void OrderBoat(float speed) {
    if (!g_havePad || g_active < 0 || !Alive(g_driver) || !Alive(g_live[g_active])) return;
    nat::Call(kBoatMission, g_driver, g_live[g_active], 0, 0, g_padX, g_padY, g_padZ, 4, speed, 786469, 4.0f, 7);
    g_routeSpeed = speed;
    g_retaskAt = GetTickCount64();
}

float ApproachSpeed(float gap, float climb, bool boat) {
    if (boat) return gap > 38.0f ? 22.0f : gap > 16.0f ? 9.0f : 3.0f;
    // A hairpin or a freeway ramp, not a flat boulevard.
    if (climb > 12.0f) return gap > 30.0f ? 10.0f : 6.0f;
    return gap > 28.0f ? 12.0f : 6.0f;
}

void DriveToward(int player) {
    if (!Alive(g_driver) || g_active < 0 || !Alive(g_live[g_active])) return;
    const ScrVec pos = nat::Coords(player);
    const float heading = nat::Invoke<float>(kGetHeading, player);
    const float yaw = heading * 3.14159265f / 180.0f;
    float x = pos.x + std::cos(yaw) * 5.0f;
    float y = pos.y + std::sin(yaw) * 5.0f;
    float z = pos.z;
    ScrVec curb{};
    float curbHeading = heading;
    if (RoadNodeAt(pos.x, pos.y, pos.z, curb, curbHeading) && std::fabs(curb.z - pos.z) < 4.0f) {
        // Stay on the lane. A point pulled onto the sidewalk runs the car into a wall.
        const float roadYaw = curbHeading * 0.017453293f;
        x = curb.x - std::sin(roadYaw) * 8.0f;
        y = curb.y + std::cos(roadYaw) * 8.0f;
        z = curb.z;
    }
    g_aim = pos;
    RememberPad(x, y, z);
    const ScrVec car = nat::Coords(g_live[g_active]);
    g_routeSpeed = ApproachSpeed(FlatDistance(car.x, car.y, x, y), std::fabs(car.z - z), false);
    nat::Invoke<int>(kDriveTo, g_driver, g_live[g_active], x, y, z, g_routeSpeed, kDriveStyle, 7.0f);
    nat::Invoke<int>(kKeepTask, g_driver, 1);
    g_yielding = false;
    g_retaskAt = GetTickCount64();
}

bool PutDriver(int vehicle, float heading) {
    const unsigned int model = CrewModel();
    if (nat::Invoke<int>(kHasModelLoaded, model) == 0) return false;
    const ScrVec pos = nat::Coords(vehicle);
    const int ped = nat::Invoke<int>(kCreatePed, 4, model, pos.x, pos.y, pos.z, heading, 0, 0);
    ForgetModel(model);
    if (ped == 0) return false;
    nat::Invoke<int>(kMissionEntity, ped, 1, 1);
    nat::Invoke<int>(kBlocking, ped, 1);
    nat::Invoke<int>(kFlee, ped, 0, 0);
    nat::Invoke<int>(kCombat, ped, 17, 0);
    nat::Invoke<int>(kKeepTask, ped, 1);
    nat::Invoke<int>(kDriverAbility, ped, 1.0f);
    nat::Invoke<int>(kDriverAggression, ped, 0.0f);
    Tough(ped, true);
    Tough(vehicle, true);
    nat::Invoke<int>(kIntoVehicle, ped, vehicle, -1);
    g_driver = ped;
    return true;
}

void PlaceVehicle(int vehicle, float x, float y, float z, float heading) {
    nat::Invoke<int>(kSetCoords, vehicle, x, y, z + (g_mode == 0 ? 0.4f : 0.0f), 0, 0, 0, 0);
    nat::Invoke<int>(kSetHeading, vehicle, heading);
    nat::Invoke<int>(kForwardSpeed, vehicle, 0.0f);
    if (g_mode == 0) {
        nat::Invoke<int>(kOnGround, vehicle, 5.0f);
        // Settling onto a sloped deck can scrape the car. Hand it over repaired.
        nat::Invoke<int>(kFixed, vehicle);
        nat::Invoke<int>(kEngineOn, vehicle, 1, 1, 0);
    }
}

int SpawnVehicle(int slot, float x, float y, float z, float heading) {
    const Slot& saved = g_slots[slot];
    const int vehicle = nat::Invoke<int>(kCreateVehicle, saved.model, x, y, z, heading, 0, 0, 0);
    ForgetModel(saved.model);
    if (vehicle == 0) return 0;
    PlaceVehicle(vehicle, x, y, z, heading);
    ApplyLook(vehicle, saved);
    // A second call wants a fresh vehicle. Drop the previous one only after this one exists.
    int previous = g_live[slot];
    g_live[slot] = vehicle;
    if (previous != 0 && previous != vehicle) {
        const int player = nat::PlayerPedId();
        if (nat::VehiclePedIsIn(player) == previous && WornOut(previous))
            nat::Invoke<int>(kLeaveVehicle, player, previous, 16);
        if (nat::VehiclePedIsIn(player) != previous) DeleteHandle(previous);
    }
    return vehicle;
}

void LiftOff(int vehicle, float x, float y, float z, float heading) {
    nat::Invoke<int>(kSetCoords, vehicle, x, y, z, 0, 0, 0, 0);
    nat::Invoke<int>(kSetHeading, vehicle, heading);
    nat::Invoke<int>(kEngineOn, vehicle, 1, 1, 0);
}

bool BeginBoat(int player, int slot) {
    ForgetStale(slot);
    const ScrVec pos = nat::Coords(player);
    ScrVec spot{};
    ScrVec launch{};
    float launchHeading = 0.0f;
    if (!FindWater(pos, spot) || !BoatLaunch(pos, spot, launch, launchHeading)) {
        ForgetModel(g_slots[slot].model);
        ForgetModel(CrewModel());
        Say("No open water nearby");
        StopDelivery(true);
        return false;
    }
    RememberPad(spot.x, spot.y, spot.z);
    g_aim = pos;
    if (SpawnVehicle(slot, launch.x, launch.y, launch.z, launchHeading) == 0) {
        ForgetModel(CrewModel());
        Say("Vehicle model did not load");
        StopDelivery(true);
        return false;
    }
    if (!Alive(g_live[slot]) || !PutDriver(g_live[slot], launchHeading)) {
        ForgetModel(CrewModel());
        Say("Vehicle model did not load");
        StopDelivery(true);
        return false;
    }
    ForgetModel(g_slots[slot].model);
    ForgetModel(CrewModel());
    ApplyMods(g_live[slot], g_slots[slot]);
    nat::Invoke<int>(kEngineOn, g_live[slot], 1, 1, 0);
    g_repaint = g_live[slot];
    g_repaintSlot = slot;
    g_repaintLeft = 1;
    AttachBlip(g_live[slot]);
    OrderBoat(ApproachSpeed(FlatDistance(launch.x, launch.y, spot.x, spot.y), 0.0f, true));
    g_phase = Phase::Drive;
    g_phaseAt = GetTickCount64();
    Say("Your boat is on the way");
    return true;
}

bool BeginAir(int player, int slot) {
    ForgetStale(slot);
    const ScrVec pos = nat::Coords(player);
    const bool heli = nat::Invoke<int>(kClassFromModel, g_slots[slot].model) == 15;
    ScrVec lower{}, upper{};
    nat::ModelDimensions(g_slots[slot].model, &lower, &upper);
    g_rotor = heli ? std::max(8.5f, 0.5f * std::max(upper.x - lower.x, upper.y - lower.y) + 1.8f) : 11.0f;
    const float bottom = -lower.z;
    g_skid = (bottom >= 0.6f && bottom <= 5.0f) ? bottom : 1.3f;
    const float facing = nat::Invoke<float>(kGetHeading, player);
    float heading = facing;
    float x = pos.x, y = pos.y, z = pos.z + 80.0f;
    bool clear = false;
    if (heli) {
        clear = FarSpawn(pos, facing, x, y, z, heading) || PickHover(pos, facing, x, y, z, heading);
        if (!clear) {
            // A tight street can hide every offset. Stay above the caller, not a ridge.
            float surface = pos.z;
            GroundFromSky(pos.x, pos.y, pos.z, surface);
            x = pos.x;
            y = pos.y;
            z = pos.z + 75.0f;
            if (surface > pos.z - 5.0f && surface < pos.z + 35.0f) z = std::max(z, surface + 50.0f);
            heading = facing;
            clear = true;
        }
    } else {
        for (int i = 0; i < 8 && !clear; ++i) {
            heading = facing + i * 45.0f;
            const float yaw = heading * 0.017453293f;
            x = pos.x + std::sin(yaw) * 55.0f;
            y = pos.y - std::cos(yaw) * 55.0f;
            nat::Invoke<int>(kRequestCollision, x, y, pos.z);
            z = pos.z + 70.0f;
            const auto below = SightProbe(x, y, z, x, y, pos.z - 40.0f, 0, kLandingProbe, 4);
            if (!below.complete || !below.hit || below.z > z - 30.0f) continue;
            if (!ClearPath(x, y, below.z + 6.0f, x, y, z)) continue;
            if (!ClearPath(pos.x, pos.y, pos.z + 1.7f, x, y, z)) continue;
            clear = true;
        }
    }
    if (!clear) {
        ForgetModel(CrewModel());
        ForgetModel(g_slots[slot].model);
        Say("No clear approach. Move into the open.");
        StopDelivery(true);
        return false;
    }
    if (SpawnVehicle(slot, x, y, z, heading) == 0) {
        ForgetModel(CrewModel());
        Say("Vehicle model did not load");
        StopDelivery(true);
        return false;
    }
    if (!Alive(g_live[slot])) {
        ForgetModel(CrewModel());
        Say("Vehicle model did not load");
        StopDelivery(true);
        return false;
    }
    ForgetModel(g_slots[slot].model);
    ApplyMods(g_live[slot], g_slots[slot]);
    LiftOff(g_live[slot], x, y, z, heading);
    if (heli) nat::Invoke<int>(kHeliBlades, g_live[slot]);
    if (!PutDriver(g_live[slot], heading)) {
        ForgetModel(CrewModel());
        AttachBlip(g_live[slot]);
        g_phase = Phase::Idle;
        g_phaseAt = GetTickCount64();
        Say("Your aircraft is here");
        return false;
    }
    ForgetModel(CrewModel());
    g_repaint = g_live[slot];
    g_repaintSlot = slot;
    g_repaintLeft = 1;
    AttachBlip(g_live[slot]);
    if (!heli) CruiseAircraft(player);
    g_phase = Phase::Drive;
    g_phaseAt = GetTickCount64();
    Say("Your aircraft is on the way");
    return true;
}

bool BeginSpawn(int player, int slot) {
    if (g_mode == 1) return BeginAir(player, slot);
    if (g_mode == 2) return BeginBoat(player, slot);
    const unsigned int driverModel = CrewModel();
    ForgetStale(slot);
    const ScrVec pos = nat::Coords(player);
    const float heading = nat::Invoke<float>(kGetHeading, player);
    ScrVec spot{};
    float spotHeading = heading;
    if (!RoadAhead(pos.x, pos.y, pos.z, spot, spotHeading) &&
        !FindRoad(pos.x, pos.y, pos.z, spot, spotHeading)) {
        ForgetModel(g_slots[slot].model);
        ForgetModel(driverModel);
        Say("Move closer to a road");
        StopDelivery(true);
        return false;
    }
    if (SpawnVehicle(slot, spot.x, spot.y, spot.z, spotHeading) == 0 || !Alive(g_live[slot])) {
        ForgetModel(driverModel);
        Say("Vehicle model did not load");
        StopDelivery(true);
        return false;
    }
    ForgetModel(g_slots[slot].model);
    ApplyMods(g_live[slot], g_slots[slot]);
    g_repaint = g_live[slot];
    g_repaintSlot = slot;
    g_repaintLeft = 1;
    AttachBlip(g_live[slot]);
    const float face = nat::Invoke<float>(kGetHeading, g_live[slot]);
    if (!PutDriver(g_live[slot], face)) {
        ForgetModel(driverModel);
        Say("Driver unavailable");
        StopDelivery(true);
        return false;
    }
    g_phase = Phase::Drive;
    g_phaseAt = GetTickCount64();
    DriveToward(player);
    Say("Your vehicle is on the way");
    return true;
}

void SaveCurrent(int player) {
    if (Unavailable(player)) return;
    if (CharacterOf(nat::Model(player)) < 0) {
        Say("Only Michael, Franklin, or Trevor");
        return;
    }
    const int character = CharacterOf(nat::Model(player));
    if (!nat::PedInVehicle(player)) {
        Say("Get in the driver's seat");
        return;
    }
    const int vehicle = nat::VehiclePedIsIn(player);
    if (vehicle == 0 || nat::Invoke<int>(kSeatPed, vehicle, -1, 0) != player) {
        Say("Get in the driver's seat");
        return;
    }
    const int klass = nat::VehicleClass(vehicle);
    if (klass == 21) {
        Say("Trains cannot be saved");
        return;
    }
    const int slot = SlotOf(character, KindOf(klass));
    int previous = g_live[slot];
    Capture(g_slots[slot], vehicle);
    MarkOwned(vehicle);
    g_live[slot] = vehicle;
    if (previous != 0 && previous != vehicle && nat::VehiclePedIsIn(player) != previous) ReleaseHandle(previous);
    if (g_active == slot) StopDelivery(true);
    g_live[slot] = vehicle;
    if (!WriteFile()) Say("Could not save the vehicle");
    else Say(SavedText(KindOf(klass)));
}

void StartCall(int player, int kind) {
    if (Unavailable(player)) return;
    const int character = CharacterOf(nat::Model(player));
    if (character < 0) {
        Say("Only Michael, Franklin, or Trevor");
        return;
    }
    const int slot = SlotOf(character, kind);
    if (!g_slots[slot].used || g_slots[slot].model == 0) {
        Say(MissingText(kind));
        return;
    }
    if (g_phase != Phase::Idle) {
        Say("Your vehicle is on the way");
        return;
    }
    ForgetStale(slot);
    LeaveWorn(player, slot);
    if (g_live[slot] != 0 && !WornOut(g_live[slot]) && nat::PedInVehicle(player) &&
        nat::VehiclePedIsIn(player) == g_live[slot]) {
        Say("You are already in it");
        return;
    }
    ClearBlip();
    g_active = slot;
    g_mode = kind;
    g_callLine = 0;
    g_routeSpeed = 0.0f;
    g_yielding = false;
    g_nextCheck = 0;
    g_stillSince = 0;
    g_search = {};
    g_landing = false;
    g_havePad = false;
    g_rescan = false;
    g_badUntil = 0;
    g_hoverOn = false;
    g_touchAt = 0;
    g_padBusy = false;
    g_bladeSince = 0;
    g_driverTries = 0;
    g_spoke = false;
    g_phaseAt = GetTickCount64();
    // A chase cancels the phone animation, so a wanted player goes straight to the delivery.
    if (PlayerWanted()) {
        Say(CallingText(kind));
        nat::Invoke<int>(kRequestModel, g_slots[slot].model);
        if (NeedsCrew()) nat::Invoke<int>(kRequestModel, CrewModel());
        g_phase = Phase::WaitModel;
        return;
    }
    g_phase = Phase::Phone;
    nat::Invoke<int>(kPhoneTimed, player, static_cast<int>(kCallDuration));
    Say(CallingText(kind));
}

void FinishDrop() {
    SolidHeli(true);
    if (g_active >= 0) {
        FreezeHeli(g_live[g_active], false);
        Tough(g_live[g_active], false);
    }
    Tough(g_driver, false);
    const int slot = g_active;
    const int kept = slot >= 0 ? g_live[slot] : 0;
    DismissDriver();
    ClearBlip();
    g_phase = Phase::Idle;
    g_active = -1;
    if (slot >= 0) g_live[slot] = kept;
    if (!g_spoke) Say("Your vehicle is here");
}

void TickPhone(int player) {
    const int slot = g_active;
    if (slot < 0 || !g_slots[slot].used || CharacterOf(nat::Model(player)) != slot / 3) {
        StopDelivery(true);
        return;
    }
    const ULONGLONG elapsed = GetTickCount64() - g_phaseAt;
    // These two speech contexts exist for all three protagonists. TAXI_HAIL
    // would make the caller shout for a cab even when ordering a boat.
    if (elapsed < kCallDuration) {
        if (g_callLine == 0 && elapsed >= 850) {
            nat::Invoke<int>(kSpeech, player, "GENERIC_HI", "SPEECH_PARAMS_FORCE", 0);
            Say(g_mode == 0 ? "Could you bring my car over?" :
                g_mode == 2 ? "Can you bring my boat around?" :
                nat::Invoke<int>(kClassFromModel, g_slots[slot].model) == 15 ?
                    "Can you send my helicopter over?" : "Can you send my plane over?");
            g_callLine = 1;
        } else if (g_callLine == 1 && elapsed >= 2950) {
            nat::Invoke<int>(kSpeech, player, "GENERIC_THANKS", "SPEECH_PARAMS_FORCE", 0);
            g_callLine = 2;
        }
        return;
    }
    // Let the timed animation finish on its own. Clearing all tasks also
    // cancels whatever the player started doing while on the phone.
    ForgetStale(slot);
    LeaveWorn(player, slot);
    if (g_live[slot] != 0 && !WornOut(g_live[slot]) && nat::VehiclePedIsIn(player) == g_live[slot]) {
        Say("You are already in it");
        g_phase = Phase::Idle;
        g_active = -1;
        g_phaseAt = GetTickCount64();
        return;
    }
    if (nat::Invoke<int>(kModelIsVehicle, g_slots[slot].model) == 0) {
        Say("Vehicle model did not load");
        StopDelivery(true);
        return;
    }
    nat::Invoke<int>(kRequestModel, g_slots[slot].model);
    if (NeedsCrew()) nat::Invoke<int>(kRequestModel, CrewModel());
    g_phase = Phase::WaitModel;
    g_phaseAt = GetTickCount64();
}

void TickWait(int player) {
    const int slot = g_active;
    if (slot < 0) {
        StopDelivery(true);
        return;
    }
    const unsigned int model = g_slots[slot].model;
    const unsigned int driverModel = CrewModel();
    nat::Invoke<int>(kRequestModel, model);
    if (NeedsCrew()) nat::Invoke<int>(kRequestModel, driverModel);
    const bool vehicleReady = nat::Invoke<int>(kHasModelLoaded, model) != 0;
    const bool driverReady = !NeedsCrew() || nat::Invoke<int>(kHasModelLoaded, driverModel) != 0;
    if (!vehicleReady || !driverReady) {
        if (GetTickCount64() - g_phaseAt > 8000) {
            ForgetModel(model);
            if (NeedsCrew()) ForgetModel(driverModel);
            Say("Vehicle model did not load");
            StopDelivery(true);
        }
        return;
    }
    BeginSpawn(player, slot);
}

void BeginExit(int vehicle) {
    nat::Invoke<int>(kSetVelocity, vehicle, 0.0f, 0.0f, 0.0f);
    FreezeHeli(vehicle, false);
    SolidHeli(true);
    Tough(vehicle, false);
    Tough(g_driver, false);
    if (!Alive(g_driver) || g_phase != Phase::Drive) return;
    ForgetCar(g_driver);
    nat::Invoke<int>(kLeaveVehicle, g_driver, vehicle, 0);
    g_phase = Phase::Drop;
    g_phaseAt = GetTickCount64();
}

bool Settled(bool ready, ULONGLONG now);

// Highest solid point under the skid footprint, measured every frame. A ground
// height guessed once can be a bush or a sign; stopping there and letting go is
// the sudden last-meter drop. Foliage is skipped because skids pass through it.
bool GroundUnder(int vehicle, float x, float y, float z, float& ground) {
    constexpr int kSolid = 1 | 2 | 16;
    const float offsets[5][2] = {{0.0f, 0.0f}, {1.4f, 0.0f}, {-1.4f, 0.0f}, {0.0f, 1.4f}, {0.0f, -1.4f}};
    bool any = false;
    for (const auto& offset : offsets) {
        const float px = x + offset[0];
        const float py = y + offset[1];
        const auto hit = SightProbe(px, py, z, px, py, z - 120.0f, vehicle, kSolid, 4);
        if (!hit.complete || !hit.hit) continue;
        if (!any || hit.z > ground) ground = hit.z;
        any = true;
    }
    return any;
}

// The spot cannot be used. Stay nearby and look again around the caller,
// instead of climbing away and making another approach.
void DropPad(bool blacklist) {
    if (blacklist) {
        g_badX = g_padX;
        g_badY = g_padY;
        g_badUntil = GetTickCount64() + 12000;
    }
    g_havePad = false;
    g_landing = false;
    g_bladeSince = 0;
    g_touchAt = 0;
    g_padBusy = false;
    g_search = {};
    g_nextCheck = 0;
    g_rescan = true;
}

float TurnToward(float current, float target, float maxStep) {
    float diff = std::fmod(target - current, 360.0f);
    if (diff > 180.0f) diff -= 360.0f;
    if (diff < -180.0f) diff += 360.0f;
    diff = std::max(-maxStep, std::min(maxStep, diff));
    return std::fmod(current + diff + 360.0f, 360.0f);
}

// The stock pilot either circles or dives onto the pad. Fly the helicopter here:
// in from far away at a height that clears the ground ahead, level over the pad,
// then one vertical descent that slows down as the skids near the ground.
void FlyHeli(int vehicle, const ScrVec& who, ULONGLONG now) {
    if (!g_hoverOn) {
        const ScrVec craft = nat::Coords(vehicle);
        g_hoverX = craft.x;
        g_hoverY = craft.y;
        g_hoverZ = craft.z;
        g_hoverHead = nat::Invoke<float>(kGetHeading, vehicle);
        g_flySpeed = 0.0f;
        g_touchAt = 0;
        g_retaskAt = 0;
        g_dropAt = now;
        g_hoverOn = true;
    }
    // Physics and the pilot task both plant a helicopter once the skids are near
    // the ground. Hold it still and move it only by the step below.
    FreezeHeli(vehicle, true);
    float dt = (now - g_dropAt) * 0.001f;
    if (dt <= 0.0f) dt = 0.016f;
    if (dt > 0.05f) dt = 0.05f;
    g_dropAt = now;

    float tx = g_hoverX;
    float ty = g_hoverY;
    const float fromPlayer = FlatDistance(g_hoverX, g_hoverY, who.x, who.y);
    const bool stay = g_rescan && fromPlayer < 80.0f;
    if (g_havePad) {
        tx = g_padX;
        ty = g_padY;
    } else if (!stay && fromPlayer > 35.0f) {
        // No pad yet: come in and wait a little way off the caller.
        tx = who.x + (g_hoverX - who.x) / fromPlayer * 35.0f;
        ty = who.y + (g_hoverY - who.y) / fromPlayer * 35.0f;
    }
    const float gap = FlatDistance(g_hoverX, g_hoverY, tx, ty);

    float ground = 0.0f;
    const bool known = GroundUnder(vehicle, g_hoverX, g_hoverY, g_hoverZ, ground);
    if (!known) ground = g_havePad ? g_padZ : who.z;
    const float clearance = g_hoverZ - g_skid - ground;

    const bool descending = g_havePad && gap < 1.0f && g_flySpeed < 1.5f;
    if (!descending) {
        g_touchAt = 0;
        if (g_havePad && now >= g_nextCheck) {
            g_nextCheck = now + 800;
            const bool moved = FlatDistance(who.x, who.y, g_aim.x, g_aim.y) > 30.0f || std::fabs(who.z - g_aim.z) > 4.0f;
            const bool blocked = PadOccupied(g_padX, g_padY, g_padZ);
            if (moved || blocked) {
                DropPad(blocked);
                return;
            }
        }
        // Ease in and ease out. Never faster than a delivery pilot would fly near people.
        const float want = std::min(28.0f, std::max(2.5f, gap * 0.45f));
        if (g_flySpeed < want) g_flySpeed = std::min(want, g_flySpeed + 5.0f * dt);
        else g_flySpeed = std::max(want, g_flySpeed - 7.0f * dt);
        if (gap > 0.05f) {
            const float dirX = (tx - g_hoverX) / gap;
            const float dirY = (ty - g_hoverY) / gap;
            const float step = std::min(gap, g_flySpeed * dt);
            g_hoverX += dirX * step;
            g_hoverY += dirY * step;
            if (gap > 4.0f) g_hoverHead = TurnToward(g_hoverHead, std::atan2(-dirX, dirY) * 57.2957795f, 70.0f * dt);
        } else {
            g_flySpeed = 0.0f;
        }
        float cruise = who.z + 55.0f;
        if (g_havePad) {
            // Already low and close: slide across to the new pad, do not climb back up.
            const bool low = gap < 70.0f && g_hoverZ < g_padZ + 22.0f;
            cruise = low ? g_hoverZ : g_padZ + (gap > 70.0f ? 45.0f : 25.0f);
        } else if (stay) {
            cruise = g_hoverZ;
        }
        cruise = std::max(cruise, ground + g_skid + 18.0f);
        if (gap > 1.0f) {
            // Look ahead along the path so a ridge or a tower is climbed over in time.
            for (float ahead : {25.0f, 70.0f}) {
                const float reach = std::min(ahead, gap);
                float surface = 0.0f;
                if (GroundFromSky(g_hoverX + (tx - g_hoverX) / gap * reach, g_hoverY + (ty - g_hoverY) / gap * reach,
                                  g_hoverZ, surface))
                    cruise = std::max(cruise, surface + 22.0f);
            }
        }
        const float dz = cruise - g_hoverZ;
        const float rate = dz > 0.0f ? (clearance < 10.0f ? 8.0f : 5.0f) : 3.0f;
        const float stepZ = std::max(-rate * dt, std::min(rate * dt, dz));
        g_hoverZ += stepZ;
    } else {
        g_landing = true;
        if (FlatDistance(who.x, who.y, g_aim.x, g_aim.y) > 60.0f && clearance > 8.0f) {
            DropPad(false);
            return;
        }
        if (now >= g_nextCheck) {
            g_nextCheck = now + 500;
            g_padBusy = PadOccupied(g_padX, g_padY, g_padZ);
        }
        const bool blades = RotorDisk(g_hoverX, g_hoverY, g_hoverZ + 1.6f);
        if (!blades || g_padBusy) {
            // Hold the hover instead of cutting into a branch or settling on someone.
            if (!g_bladeSince) g_bladeSince = now;
            if (now - g_bladeSince > 2500) {
                DropPad(true);
                return;
            }
        } else {
            g_bladeSince = 0;
            if (clearance > 0.06f) {
                g_touchAt = 0;
                // 3.5 m/s high up, easing to 0.7 m/s for the last meter and a half.
                const float rate = std::max(0.7f, std::min(3.5f, clearance * 0.45f));
                const float stepZ = std::min(clearance - 0.05f, rate * dt);
                g_hoverZ -= stepZ;
            } else {
                // A probe that starts inside the body can report the skids as the ground.
                // Check again from above before letting the helicopter go.
                const auto hit = SightProbe(g_hoverX, g_hoverY, g_hoverZ + 40.0f, g_hoverX, g_hoverY,
                                            g_hoverZ - 25.0f, vehicle, 1 | 2 | 16, 4);
                const float skyClear = (hit.complete && hit.hit) ? g_hoverZ - g_skid - hit.z : clearance;
                if (skyClear > 0.35f) {
                    g_touchAt = 0;
                    g_hoverZ -= std::min(skyClear - 0.05f, 0.7f * dt);
                } else if (!g_touchAt) {
                    g_touchAt = now;
                }
            }
        }
    }

    PutInSky(vehicle, g_hoverX, g_hoverY, g_hoverZ, g_hoverHead);
    // The skids are on the measured ground. Let the rotor settle, then the pilot steps out.
    if (g_touchAt && now - g_touchAt >= 1200) BeginExit(vehicle);
}

bool Settled(bool ready, ULONGLONG now) {
    if (!ready) {
        g_stillSince = 0;
        return false;
    }
    if (!g_stillSince) g_stillSince = now;
    return now - g_stillSince >= 550;
}

void TickHeli(int player, int vehicle, const ScrVec& who, ULONGLONG now) {
    // Look for a pad while it is still on the way in.
    if (!g_havePad && now >= g_nextCheck) {
        ScrVec pad{};
        if (FindLanding(player, who, pad)) {
            if (FlatDistance(who.x, who.y, g_search.origin.x, g_search.origin.y) <= 36.0f &&
                std::fabs(who.z - g_search.origin.z) <= 8.0f) {
                g_aim = g_search.origin;
                RememberPad(pad.x, pad.y, pad.z);
                g_rescan = false;
                g_padBusy = false;
                g_bladeSince = 0;
                g_nextCheck = now + 800;
            }
        } else if (!g_search.active) {
            g_nextCheck = now + 650;
        }
    }
    FlyHeli(vehicle, who, now);
}

void TickAir(int player, int vehicle, const ScrVec& who, const ScrVec& craft, float speed, ULONGLONG now) {
    if (nat::VehicleClass(vehicle) == 15) {
        TickHeli(player, vehicle, who, now);
        return;
    }
    if (!g_havePad) {
        if (now < g_nextCheck) return;
        ScrVec pad{};
        if (!FindLanding(player, who, pad)) {
            if (!g_search.active) g_nextCheck = now + 650;
            return;
        }
        if (FlatDistance(who.x, who.y, g_search.origin.x, g_search.origin.y) > 36.0f ||
            std::fabs(who.z - g_search.origin.z) > 8.0f) return;
        g_aim = g_search.origin;
        RememberPad(pad.x, pad.y, pad.z);
        g_nextCheck = now + 450;
        OrderAircraft(false);
        return;
    }

    const float gap = FlatDistance(craft.x, craft.y, g_padX, g_padY);
    const float above = craft.z - g_padZ;
    const bool landed = g_landing && gap < 10.0f && std::fabs(above) < 4.5f && speed < 0.9f &&
                        !nat::Invoke<int>(kInAir, vehicle);
    if (Settled(landed, now)) {
        BeginExit(vehicle);
        return;
    }
    if (landed) return;
    if (!g_landing && gap <= 70.0f) OrderAircraft(true);
    else if (gap > 70.0f && now - g_retaskAt > 4500) OrderAircraft(false);
}

void TickBoat(int vehicle, const ScrVec& who, const ScrVec& craft, float speed, ULONGLONG now) {
    bool changed = false;
    if (now >= g_nextCheck && FlatDistance(who.x, who.y, g_aim.x, g_aim.y) > 7.0f) {
        g_nextCheck = now + 900;
        ScrVec spot{};
        if (FindWater(who, spot)) {
            g_aim = who;
            if (FlatDistance(spot.x, spot.y, g_padX, g_padY) > 5.0f) {
                RememberPad(spot.x, spot.y, spot.z);
                changed = true;
                g_stillSince = 0;
            }
        }
    }
    const float gap = FlatDistance(craft.x, craft.y, g_padX, g_padY);
    if (Settled(gap < 9.0f && speed < 1.2f, now)) {
        BeginExit(vehicle);
        return;
    }
    const float target = ApproachSpeed(gap, 0.0f, true);
    if (changed || (target != g_routeSpeed && now - g_retaskAt > 500) ||
        (gap >= 9.0f && speed < 0.8f && now - g_retaskAt > 4000)) OrderBoat(target);
}

// With red lights ignored, the danger is a junction: a car crossing or coming
// head-on in front. Same-direction traffic is overtaken by the drive task.
bool CrossTrafficAhead(int vehicle, const ScrVec& car, float speed) {
    const float yaw = nat::Invoke<float>(kGetHeading, vehicle) * 0.017453293f;
    const float fx = -std::sin(yaw);
    const float fy = std::cos(yaw);
    const float reach = 7.0f + speed * 1.6f;
    int handles[256];
    const int count = shv::WorldGetAllVehicles(handles, 256);
    for (int i = 0; i < count && i < 256; ++i) {
        const int id = handles[i];
        if (!id || id == vehicle || !nat::Exists(id)) continue;
        const ScrVec pos = nat::Coords(id);
        if (std::fabs(pos.z - car.z) > 4.0f) continue;
        const float rx = pos.x - car.x;
        const float ry = pos.y - car.y;
        const float along = rx * fx + ry * fy;
        if (along < 2.0f || along > reach) continue;
        const float side = std::fabs(rx * fy - ry * fx);
        // The path ahead plus the width a crossing car covers before we arrive.
        if (side > 3.0f + along * 0.35f) continue;
        const float otherSpeed = nat::Invoke<float>(kGetSpeed, id);
        if (otherSpeed < 1.5f) continue;
        const float otherYaw = nat::Invoke<float>(kGetHeading, id) * 0.017453293f;
        const float same = -std::sin(otherYaw) * fx + std::cos(otherYaw) * fy;
        if (same > 0.7f) continue;
        // Oncoming traffic in its own lane passes by.
        if (same < -0.7f && side > 2.0f) continue;
        // Its path has to come into our lane, not run alongside it.
        const float ox = -std::sin(otherYaw);
        const float oy = std::cos(otherYaw);
        const float closing = -(rx * ox + ry * oy) / std::sqrt(rx * rx + ry * ry);
        if (side > 3.0f && closing < 0.2f) continue;
        return true;
    }
    return false;
}

void TickDrive(int player) {
    const int slot = g_active;
    if (slot < 0 || !Alive(g_live[slot])) {
        StopDelivery(true);
        return;
    }
    const int vehicle = g_live[slot];
    if (nat::Invoke<int>(kSeatPed, vehicle, -1, 0) == player) {
        // Never put a replacement driver in the player's seat.
        FinishDrop();
        return;
    }
    if (!Alive(g_driver) || nat::Invoke<int>(kPedInVehicle, g_driver, vehicle, 0) == 0) {
        const unsigned int driverModel = CrewModel();
        nat::Invoke<int>(kRequestModel, driverModel);
        if (nat::Invoke<int>(kHasModelLoaded, driverModel) == 0) return;
        ReleaseHandle(g_driver);
        if (!PutDriver(vehicle, nat::Invoke<float>(kGetHeading, vehicle))) {
            if (++g_driverTries >= 2) FinishDrop();
            return;
        }
        if (g_mode == 0) DriveToward(player);
        else if (g_mode == 2) OrderBoat(g_routeSpeed);
        else if (nat::VehicleClass(vehicle) == 15) g_retaskAt = 0;
        else if (g_havePad) OrderAircraft(g_landing);
        else CruiseAircraft(player);
        return;
    }
    const ScrVec car = nat::Coords(vehicle);
    const ScrVec who = nat::VehiclePedIsIn(player) == vehicle ? g_aim : nat::Coords(player);
    const float speed = nat::Invoke<float>(kGetSpeed, vehicle);
    const ULONGLONG now = GetTickCount64();
    if (g_mode == 1) return TickAir(player, vehicle, who, car, speed, now);
    if (g_mode == 2) return TickBoat(vehicle, who, car, speed, now);

    const float gap = FlatDistance(car.x, car.y, g_padX, g_padY);
    const float playerGap = FlatDistance(car.x, car.y, who.x, who.y);
    const float moved = FlatDistance(g_aim.x, g_aim.y, who.x, who.y);
    const bool nearPlayer = playerGap < 7.0f;
    const bool parked = (nearPlayer || (gap < 4.5f && moved < 5.0f)) && std::fabs(car.z - who.z) < 8.0f &&
                        std::fabs(car.z - g_padZ) < 6.0f;
    // A car that has fallen onto the road below an overpass, or stalled on a
    // hairpin, should not sit there for the rest of the trip.
    if (!parked && speed < 1.2f && playerGap > 28.0f) {
        if (!g_stillSince) g_stillSince = now;
        if (now - g_stillSince > 7000) {
            g_stillSince = 0;
            ScrVec here{};
            float hereHeading = 0.0f;
            if (LevelNode(who.x, who.y, who.z, here, hereHeading)) {
                const float yaw = hereHeading * 0.017453293f;
                for (int dir = 0; dir < 2; ++dir) {
                    const float sign = dir == 0 ? 1.0f : -1.0f;
                    ScrVec node{};
                    float nodeHeading = 0.0f;
                    const float x = here.x - std::sin(yaw) * sign * 120.0f;
                    const float y = here.y + std::cos(yaw) * sign * 120.0f;
                    if (!LevelNode(x, y, here.z, node, nodeHeading)) continue;
                    if (FlatDistance(who.x, who.y, node.x, node.y) < 80.0f) continue;
                    if (SeenFromCamera(node.x, node.y, node.z) || !RoadSpotOpen(node, nodeHeading)) continue;
                    FaceToward(who.x, who.y, node, nodeHeading, nodeHeading);
                    PlaceVehicle(vehicle, node.x, node.y, node.z, nodeHeading);
                    DriveToward(player);
                    break;
                }
            }
            return;
        }
    } else if (!parked) {
        g_stillSince = 0;
    }
    if (Settled(parked && speed < 0.9f, now)) {
        nat::Invoke<int>(kFixed, vehicle);
        BeginExit(vehicle);
        return;
    }
    if (parked && speed > 1.0f && now >= g_nextCheck) {
        nat::Invoke<int>(kTempAction, g_driver, vehicle, 1, 900);
        g_nextCheck = now + 950;
        return;
    }
    if (!parked) {
        // Ease off for a car crossing the junction, then carry on at route speed.
        const bool cross = CrossTrafficAhead(vehicle, car, speed);
        if (cross && !g_yielding) {
            nat::Invoke<int>(kCruiseSpeed, g_driver, 0.0f);
            g_yielding = true;
            g_retaskAt = now;
        } else if (!cross && g_yielding && now - g_retaskAt > 400) {
            nat::Invoke<int>(kCruiseSpeed, g_driver, g_routeSpeed);
            g_yielding = false;
            g_retaskAt = now;
        }
        if (g_yielding) {
            g_stillSince = 0;
            return;
        }
    }
    if (!parked && speed >= 1.2f && now - g_retaskAt > 500 &&
        (moved >= 5.0f || ApproachSpeed(gap, std::fabs(car.z - g_padZ), false) != g_routeSpeed)) {
        DriveToward(player);
    }
}

void SendDriverAway(int player, int vehicle) {
    if (!Alive(g_driver) || g_spoke) return;
    g_spoke = true;
    nat::Invoke<int>(kSpeech, g_driver, "GENERIC_HI", "SPEECH_PARAMS_FORCE", 0);
    if (g_mode == 1) Say("Here is your aircraft.");
    else if (g_mode == 2) Say("Here is your boat.");
    else Say("Here is your car.");
    nat::Invoke<int>(kOwned, vehicle, 1);
    nat::Invoke<int>(kStolen, vehicle, 0);
    nat::Invoke<int>(kHandbrake, vehicle, 0);
    const ScrVec car = nat::Coords(vehicle);
    const ScrVec who = nat::Coords(player);
    float dx = car.x - who.x;
    float dy = car.y - who.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len > 0.5f) {
        dx /= len;
        dy /= len;
    } else {
        dx = 1.0f;
        dy = 0.0f;
    }
    float reach = 16.0f;
    if (g_mode == 2) {
        dx = -dx;
        dy = -dy;
        reach = 22.0f;
    }
    nat::Invoke<int>(kBlocking, g_driver, 1);
    nat::Invoke<int>(kWalkTo, g_driver, car.x + dx * reach, car.y + dy * reach, car.z, 1.0f, -1, 1.0f, 0, 0.0f);
    DismissDriver();
}

void TickDrop(int player) {
    const int slot = g_active;
    if (slot < 0 || !Alive(g_live[slot])) {
        StopDelivery(true);
        return;
    }
    const int vehicle = g_live[slot];
    const bool playerIn = nat::PedInVehicle(player) && nat::VehiclePedIsIn(player) == vehicle;
    const bool inside = Alive(g_driver) && nat::Invoke<int>(kPedInVehicle, g_driver, vehicle, 0) != 0;
    if (inside) {
        const float speed = nat::Invoke<float>(kGetSpeed, vehicle);
        if (g_mode == 0 && !playerIn && speed < 0.4f) nat::Invoke<int>(kHandbrake, vehicle, 1);
        if (GetTickCount64() - g_phaseAt > 6500 && speed < 1.0f &&
            (g_mode != 1 || !nat::Invoke<int>(kInAir, vehicle))) {
            nat::Invoke<int>(kLeaveVehicle, g_driver, vehicle, 0);
            g_phaseAt = GetTickCount64();
        }
        return;
    }
    if (Alive(g_driver) && !g_spoke) SendDriverAway(player, vehicle);
    if (!Alive(g_driver)) {
        nat::Invoke<int>(kHandbrake, vehicle, 0);
        FinishDrop();
        return;
    }
    nat::Invoke<int>(kHandbrake, vehicle, 0);
    DismissDriver();
    FinishDrop();
}

void TickNearbyBlip() {
    if (g_phase != Phase::Idle || g_blip == 0 || g_active < 0) return;
    const int hold = g_mode == 2 ? 90000 : 20000;
    if (GetTickCount64() - g_phaseAt > static_cast<ULONGLONG>(hold)) {
        ClearBlip();
        g_active = -1;
    }
}

}  // namespace

void Load(const std::wstring& directory) {
    g_directory = directory;
    ReadFile();
    int count = 0;
    for (const Slot& slot : g_slots) {
        if (slot.used) ++count;
    }
    if (count > 0) modlog::Write("garage slots " + std::to_string(count));
}

std::string Notice() {
    if (g_notice.empty() || GetTickCount64() - g_noticeAt > 4000) return {};
    return g_notice;
}

void RequestSave() { g_save.store(1); }

void RequestCall(int kind) { g_call.store(kind + 1); }

void Clear() {
    g_save.store(0);
    g_call.store(0);
}

void FinishRepaint() {
    if (g_repaintLeft <= 0 || g_repaintSlot < 0 || g_repaint == 0) return;
    if (!Alive(g_repaint) || !OurCar(g_repaintSlot, g_repaint)) {
        g_repaintLeft = 0;
        g_repaint = 0;
        return;
    }
    ApplyMods(g_repaint, g_slots[g_repaintSlot]);
    --g_repaintLeft;
    if (g_repaintLeft <= 0) g_repaint = 0;
}

void Tick(int player) {
    if (player == 0) return;
    if (g_save.exchange(0)) SaveCurrent(player);
    const int call = g_call.exchange(0);
    if (call > 0) StartCall(player, call - 1);
    FinishRepaint();
    if (Unavailable(player)) {
        if (g_phase == Phase::Phone || g_phase == Phase::WaitModel) {
            if (g_active >= 0) ForgetModel(g_slots[g_active].model);
            ForgetModel(CrewModel());
            StopDelivery(true);
        }
        return;
    }
    if (g_phase == Phase::Phone) TickPhone(player);
    else if (g_phase == Phase::WaitModel) TickWait(player);
    else if (g_phase == Phase::Drive) TickDrive(player);
    else if (g_phase == Phase::Drop) TickDrop(player);
    else TickNearbyBlip();
}

}  // namespace garage
