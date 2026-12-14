#include "names.hpp"

#include "dict.hpp"
#include "log.hpp"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

struct StoredName {
    std::string spawn;
    std::string english;
};

struct StoredPlace {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    std::string title;
};

}  // namespace

namespace names {

struct Table {
    std::unordered_map<unsigned int, StoredName> names;
    std::vector<StoredPlace> places;
};

}  // namespace names

namespace {

std::shared_ptr<const names::Table> g_table = std::make_shared<names::Table>();
// Set for the duration of names::Build on the thread doing the build.
thread_local names::Table* t_build = nullptr;
thread_local const dict::Table* t_dict = nullptr;

// Filled once before the first build and read-only afterwards, so background builds can share them.
bool g_rulesReady = false;
std::vector<std::pair<std::string, std::string>> g_prefixes;
std::unordered_map<std::string, std::string> g_words;

unsigned int Joaat(std::string_view text) {
    unsigned int hash = 0;
    for (unsigned char c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + 32);
        hash += c;
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    hash += hash << 15;
    return hash;
}

std::string Trim(std::string text) {
    size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) ++start;
    size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(start, end - start);
}

std::string Lower(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    return text;
}

std::string Capital(const std::string& word) {
    if (word.empty()) return {};
    std::string out = word;
    if (out[0] >= 'a' && out[0] <= 'z') out[0] = static_cast<char>(out[0] - 32);
    return out;
}

bool IsVariantToken(const std::string& token) {
    if (token.empty()) return true;
    size_t i = 0;
    while (i < token.size() && std::isdigit(static_cast<unsigned char>(token[i]))) ++i;
    if (i == 0) return false;
    return i == token.size() || (i + 1 == token.size());
}

std::string CutTrailingVariant(const std::string& token) {
    if (token.empty()) return token;
    int i = static_cast<int>(token.size()) - 1;
    if (i >= 1 && std::isalpha(static_cast<unsigned char>(token[i])) &&
        std::isdigit(static_cast<unsigned char>(token[i - 1]))) {
        --i;
    }
    const int digitEnd = i;
    while (i >= 0 && std::isdigit(static_cast<unsigned char>(token[i]))) --i;
    if (i >= 0 && i < digitEnd) return token.substr(0, static_cast<size_t>(i + 1));
    return token;
}

const char* kStrip[] = {
    "hei_prop_", "bkr_prop_", "ch_prop_", "xs_prop_", "ba_prop_",
    "apa_mp_h_", "apa_prop_", "gr_prop_", "imp_prop_", "ex_prop_", "sm_prop_",
    "stt_prop_", "vw_prop_", "h4_prop_", "tr_prop_", "xm3_prop_", "xm_prop_",
    "sf_prop_",     "v_ilev_", "v_res_", "v_club_", "v_med_", "v_ret_", "v_corp_",
    "v_ind_", "v_serv_", "prop_", "p_",
    "mp_m_freemode_", "mp_f_freemode_", "a_c_",
    "w_pi_", "w_sg_", "w_ar_", "w_sb_", "w_mg_", "w_sr_", "w_lr_", "w_me_", "w_ex_", "w_am_", "w_at_",
    "s_m_y_", "s_f_y_", "s_m_m_", "s_f_m_",
    "a_m_y_", "a_f_y_", "a_m_m_", "a_f_m_", "a_m_o_", "a_f_o_",
    "g_m_y_", "g_m_m_", "g_f_y_", "g_f_m_",
    "u_m_y_", "u_m_m_", "u_f_y_", "u_f_m_",
    "csb_", "cs_", "ig_", "hc_", "mp_m_", "mp_f_",
};

std::string StripCodePrefix(std::string spawn) {
    const std::string lower = spawn;
    size_t best = 0;
    for (const char* prefix : kStrip) {
        const size_t n = std::char_traits<char>::length(prefix);
        if (n > best && lower.compare(0, n, prefix) == 0) best = n;
    }
    if (best > 0 && best < lower.size()) return lower.substr(best);
    return lower;
}

bool AllDigitsFrom(const std::string& token, size_t from) {
    if (from >= token.size()) return false;
    for (size_t i = from; i < token.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(token[i]))) return false;
    }
    return true;
}

bool NoiseToken(const std::string& token) {
    if (token.empty() || IsVariantToken(token)) return true;
    if (token == "lod" || token == "slod" || token == "proxy" || token == "dummy") return true;
    if (token == "mesh" || token == "deta" || token == "proc" || token == "additions" || token == "tool") {
        return true;
    }
    if (token == "int" || token == "ext" || token == "col" || token == "fx" || token == "dlc" || token == "anim") {
        return true;
    }
    if (token == "prop" || token == "mp" || token == "cs" || token == "ld" || token == "ss" || token == "frg") {
        return true;
    }
    if (token == "propint" || token == "propintarena") return true;
    if (token.size() == 4 &&
        (token.compare(0, 3, "big") == 0 || token.compare(0, 3, "med") == 0 || token.compare(0, 3, "sml") == 0)) {
        return true;
    }
    if (token == "apa" || token == "sf" || token == "hei" || token == "vw" || token == "xm" || token == "imp" ||
        token == "gr" || token == "sum" || token == "sr" || token == "des" || token == "ba" || token == "xs" ||
        token == "uv" || token == "tg" || token == "det" || token == "rof" || token == "pi" || token == "lr") {
        return true;
    }
    int letters = 0;
    int digits = 0;
    for (unsigned char c : token) {
        if (std::isdigit(c)) ++digits;
        else if (std::isalpha(c)) ++letters;
        else return false;
    }
    if (digits > 0 && letters > 0 && letters <= 3) return true;
    if (token.compare(0, 4, "slod") == 0) return true;
    if (token[0] == 'm' && AllDigitsFrom(token, 1)) return true;
    if (token.compare(0, 3, "int") == 0 && AllDigitsFrom(token, 3)) return true;
    if (token.compare(0, 2, "mp") == 0 && token.find_first_of("0123456789") != std::string::npos) return true;
    return false;
}

bool UsableWord(const std::string& token) {
    if (!t_dict) return false;
    const Gloss gloss = dict::Lookup(*t_dict, token);
    if (!gloss.found) return false;
    if (dict::HasLevels(*t_dict)) return !gloss.level.empty();
    return true;
}

std::string KnownPiece(const std::string& token) {
    const auto mapped = g_words.find(token);
    if (mapped != g_words.end()) return mapped->second;
    if (UsableWord(token)) return Capital(token);
    return {};
}

std::string SplitPiece(const std::string& token) {
    std::string split;
    size_t i = 0;
    while (i < token.size()) {
        size_t best = 0;
        std::string bestText;
        const size_t remain = token.size() - i;
        for (size_t len = remain; len >= 3; --len) {
            const std::string part = KnownPiece(token.substr(i, len));
            if (!part.empty()) {
                best = len;
                bestText = part;
                break;
            }
            if (len == 3) break;
        }
        if (best == 0) return {};
        if (!split.empty()) split += ' ';
        split += bestText;
        i += best;
    }
    return split;
}

std::string TidyFurniture(const std::string& text) {
    if (text == "Bowl Ornate") return "Ornate Bowl";
    if (text == "Plate Large") return "Large Plate";
    if (text == "Plate Small") return "Small Plate";
    if (text == "Bed Mess") return "Messy Bed";
    if (text == "Chop Board") return "Chopping Board";
    if (text == "Bed Lamp") return "Bedside Lamp";
    if (text == "Bed Table") return "Bedside Table";
    return text;
}

// Names left after the v_res set code, when the pieces are not ordinary words.
const char* FurnitureCode(const std::string& tail) {
    const std::pair<const char*, const char*> tails[] = {
        {"chopboard", "Chopping Board"},
        {"cofcup", "Coffee Cup"},
        {"cofcupdirt", "Dirty Coffee Cup"},
        {"consolemod", "Modern Console"},
        {"consolemove", "Console Move"},
        {"consoletrad", "Traditional Console"},
        {"exball", "Exercise Ball"},
        {"bedlamp", "Bedside Lamp"},
        {"bedtable", "Bedside Table"},
        {"platelrg", "Large Plate"},
        {"platesml", "Small Plate"},
        {"bowlornate", "Ornate Bowl"},
        {"bronzvase", "Bronze Vase"},
        {"bathpot", "Bath Pot"},
        {"planttongue", "Plant Tongue"},
        {"sonbed", "Son Bed"},
        {"soncabinet", "Son Cabinet"},
        {"towelfld", "Folded Towel"},
        {"potpouri", "Potpourri"},
        {"sidetblemod", "Modern Side Table"},
        {"tblelampmod", "Modern Table Lamp"},
        {"vasechinese", "Chinese Vase"},
    };
    for (const auto& item : tails) {
        if (tail == item.first) return item.second;
    }
    return nullptr;
}

std::string FurnitureTail(const std::string& tail) {
    if (const char* coded = FurnitureCode(tail)) return coded;
    const std::string known = KnownPiece(tail);
    if (!known.empty()) return known;
    const std::string split = SplitPiece(tail);
    if (!split.empty()) return TidyFurniture(split);
    return {};
}

// v_res props glue m, md, or mb onto the object. The shortest code that leaves
// a real name wins, so mbowl is Bowl and mbbed is Bed.
std::string PeelResidential(const std::string& token) {
    // milk and mess are real words. Their tails, ilk and ess, are words too.
    if (t_dict && dict::Lookup(*t_dict, token).found) return {};
    const std::pair<const char*, size_t> prefixes[] = {{"m", 1}, {"md", 2}, {"mb", 2}};
    std::string best;
    size_t bestLen = 99;
    for (const auto& prefix : prefixes) {
        if (token.size() <= prefix.second + 2) continue;
        if (token.compare(0, prefix.second, prefix.first) != 0) continue;
        const std::string label = FurnitureTail(token.substr(prefix.second));
        if (label.empty() || prefix.second >= bestLen) continue;
        best = label;
        bestLen = prefix.second;
    }
    return best;
}

std::string EnglishPiece(const std::string& token, bool residential) {
    if (NoiseToken(token)) return {};
    const std::string known = KnownPiece(token);
    if (!known.empty()) return known;
    const std::string split = SplitPiece(token);
    if (!split.empty()) return split;
    if (residential) {
        const std::string peeled = PeelResidential(token);
        if (!peeled.empty()) return peeled;
    }
    if (token.size() <= 3) return {};
    return Capital(token);
}

std::string Humanize(const std::string& spawn) {
    const bool residential = spawn.compare(0, 6, "v_res_") == 0;
    std::string body = StripCodePrefix(spawn);
    std::string word;
    std::string result;
    auto flush = [&]() {
        if (word.empty()) return;
        word = CutTrailingVariant(word);
        size_t digit = 0;
        while (digit < word.size() && std::isdigit(static_cast<unsigned char>(word[digit]))) ++digit;
        if (digit > 0) word.erase(0, digit);
        const std::string piece = EnglishPiece(word, residential);
        if (!piece.empty()) {
            if (!result.empty()) result += ' ';
            result += piece;
        }
        word.clear();
    };
    for (char c : body) {
        if (c == '_') flush();
        else word.push_back(c);
    }
    flush();
    if (residential) return TidyFurniture(result);
    return result;
}

std::string FromPrefix(const std::string& spawn) {
    for (const auto& rule : g_prefixes) {
        if (spawn.compare(0, rule.first.size(), rule.first) == 0) return rule.second;
    }
    return {};
}

std::string MakeEnglish(const std::string& spawn) {
    std::string phrase = FromPrefix(spawn);
    if (!phrase.empty()) return phrase;
    return Humanize(spawn);
}

bool IsLodName(const std::string& spawn) {
    if (spawn.find("_lod") != std::string::npos) return true;
    if (spawn.find("_slod") != std::string::npos) return true;
    return spawn.size() >= 3 && spawn.compare(spawn.size() - 3, 3, "lod") == 0;
}

void Add(std::string spawn, std::string english) {
    spawn = Lower(Trim(std::move(spawn)));
    english = Trim(std::move(english));
    if (spawn.empty() || spawn.find(' ') != std::string::npos) return;
    auto& names = t_build->names;
    const unsigned int hash = Joaat(spawn);
    auto it = names.find(hash);
    if (it != names.end() && it->second.spawn != spawn) {
        modlog::Write("joaat collision: " + it->second.spawn + " / " + spawn);
        if (english.empty()) return;
    }
    if (it != names.end() && english.empty()) return;
    if (english.empty()) english = MakeEnglish(spawn);
    if (english.empty()) return;
    names[hash] = StoredName{std::move(spawn), std::move(english)};
}

void AddList(const char* const* list, size_t count) {
    for (size_t i = 0; i < count; ++i) Add(list[i], "");
}

void AddPairs(const std::pair<const char*, const char*>* list, size_t count) {
    for (size_t i = 0; i < count; ++i) Add(list[i].first, list[i].second);
}

void AddWord(const char* token, const char* english) { g_words.emplace(token, english); }

void BuildWords() {
    const std::pair<const char*, const char*> words[] = {
        {"atm", "ATM"}, {"tv", "TV"}, {"pc", "PC"}, {"gps", "GPS"}, {"usb", "USB"},
        {"fbi", "FIB"}, {"fib", "FIB"}, {"suv", "SUV"}, {"mg", "MG"}, {"rpg", "RPG"},
        {"smg", "SMG"}, {"bbq", "Barbecue"},
        {"box", "Box"}, {"bed", "Bed"}, {"bin", "Bin"}, {"bar", "Bar"}, {"gun", "Gun"},
        {"bag", "Bag"}, {"cup", "Cup"}, {"can", "Can"}, {"pot", "Pot"}, {"log", "Log"},
        {"fan", "Fan"}, {"key", "Key"}, {"bus", "Bus"}, {"van", "Van"}, {"cab", "Cab"},
        {"hut", "Hut"}, {"rug", "Rug"}, {"mat", "Mat"}, {"lid", "Lid"}, {"jar", "Jar"},
        {"keg", "Keg"}, {"tap", "Tap"}, {"ice", "Ice"}, {"oil", "Oil"}, {"gas", "Gas"},
        {"cop", "Cop"}, {"dog", "Dog"}, {"cat", "Cat"},
        {"door", "Door"}, {"gendoor", "Door"}, {"firedoor", "Door"},
        {"sofa", "Sofa"}, {"chair", "Chair"}, {"table", "Table"}, {"desk", "Desk"},
        {"bench", "Bench"}, {"stool", "Stool"}, {"seat", "Seat"},
        {"lamp", "Lamp"}, {"light", "Light"}, {"plant", "Plant"}, {"tree", "Tree"},
        {"bush", "Bush"}, {"palm", "Palm"}, {"fridge", "Fridge"}, {"toilet", "Toilet"},
        {"sink", "Sink"}, {"monitor", "Monitor"}, {"laptop", "Laptop"}, {"keyboard", "Keyboard"},
        {"mouse", "Mouse"}, {"printer", "Printer"}, {"phone", "Phone"}, {"radio", "Radio"},
        {"speaker", "Speaker"}, {"camera", "Camera"}, {"clock", "Clock"}, {"mirror", "Mirror"},
        {"shelf", "Shelf"}, {"cabinet", "Cabinet"}, {"drawer", "Drawer"}, {"safe", "Safe"},
        {"crate", "Crate"}, {"barrel", "Barrel"}, {"fence", "Fence"}, {"gate", "Gate"},
        {"sign", "Sign"}, {"pump", "Pump"}, {"cone", "Cone"}, {"barrier", "Barrier"},
        {"bollard", "Bollard"}, {"hydrant", "Hydrant"}, {"mailbox", "Mailbox"},
        {"dumpster", "Dumpster"}, {"trash", "Trash"}, {"cash", "Cash"}, {"gold", "Gold"},
        {"money", "Money"}, {"weed", "Weed"}, {"beer", "Beer"}, {"wine", "Wine"},
        {"food", "Food"}, {"coffee", "Coffee"}, {"burger", "Burger"}, {"pizza", "Pizza"},
        {"bottle", "Bottle"}, {"case", "Case"}, {"pile", "Pile"}, {"trolly", "Trolley"},
        {"trolley", "Trolley"}, {"register", "Register"}, {"till", "Cash Register"},
        {"computer", "Computer"}, {"screen", "Screen"}, {"guitar", "Guitar"},
        {"jukebox", "Jukebox"}, {"arcade", "Arcade Machine"}, {"sofa", "Sofa"},
        {"couch", "Couch"}, {"bedside", "Bedside Table"},
        {"streetlight", "Street Light"}, {"traffic", "Traffic"}, {"vend", "Vending"},
        {"soda", "Soda"}, {"snack", "Snack"}, {"snak", "Snack"}, {"water", "Water"},
        {"open", "Open"}, {"old", "Old"}, {"new", "New"}, {"small", "Small"}, {"large", "Large"},
        {"wood", "Wood"}, {"metal", "Metal"}, {"glass", "Glass"}, {"stone", "Stone"},
        {"concrete", "Concrete"}, {"plastic", "Plastic"},
        {"pistol", "Pistol"}, {"shotgun", "Shotgun"}, {"rifle", "Rifle"}, {"knife", "Knife"},
        {"bat", "Bat"}, {"grenade", "Grenade"}, {"molotov", "Molotov"},
        {"cctv", "CCTV"}, {"tyre", "Tire"}, {"broom", "Broom"}, {"yacht", "Yacht"},
        {"trophy", "Trophy"}, {"vault", "Vault"}, {"mansion", "Mansion"},
        {"meth", "Meth"}, {"coke", "Coke"},
        {"hotdogstand", "Hot Dog Stand"}, {"burgerstand", "Burger Stand"},
        {"chemcan", "Chemical Can"},
        {"aircon", "Air Conditioner"}, {"byard", "Boatyard"}, {"cuffs", "Handcuffs"},
        {"vinegrapes", "Vine Grapes"}, {"pistolmk", "Pistol Mk II"}, {"smgmk", "SMG Mk II"},
        {"bblock", "Barrier Block"}, {"impexp", "Import Export"}, {"mapmarker", "Map Marker"},
        {"inttruck", "Truck"}, {"carrmp", "Car Ramp"}, {"mpapyacht", "Yacht"},
        {"elev", "Elevator"}, {"scrn", "Screen"}, {"ceil", "Ceiling"}, {"champ", "Champagne"},
        {"luxe", "Deluxe"}, {"emis", "Light"}, {"deca", "Decal"}, {"refl", "Reflection"},
        {"char", "Chair"}, {"ic", "Icon"}, {"pic", "Picture"},
        {"rvrbldr", "Boulder"}, {"lflts", "Lights"}, {"trvlr", "Traveler"},
        {"carmod", "Modification"}, {"hallpart", "Hall"},
        {"bar", "Bar"},
        {"beds", "Beds"}, {"ashtray", "Ashtray"}, {"dyst", "Dystopia"},
        {"disp", "Dispenser"}, {"elecbox", "Electrical Box"}, {"gdoor", "Garage Door"},
        {"pjack", "Pump Jack"}, {"scafold", "Scaffold"}, {"scaffold", "Scaffold"},
        {"stepl", "Stepladder"}, {"turnstyle", "Turnstile"}, {"turnstile", "Turnstile"},
        {"wboard", "Whiteboard"}, {"num", "Number"}, {"billboard", "Billboard"},
        {"showroom", "Showroom"}, {"churn", "Churn"}, {"flare", "Flare"},
        {"poster", "Poster"}, {"soap", "Soap"}, {"golf", "Golf"}, {"surf", "Surf"},
        {"board", "Board"}, {"ammo", "Ammo"}, {"drug", "Drug"}, {"package", "Package"},
        {"protest", "Protest"}, {"muster", "Muster"}, {"paint", "Paint"}, {"dam", "Dam"},
        {"jewel", "Jewel"}, {"scuba", "Scuba"}, {"michael", "Michael"},
        {"trashcan", "Trash Can"}, {"trashbin", "Trash Bin"},
        {"cardbord", "Cardboard"}, {"cardboard", "Cardboard"}, {"roadcone", "Traffic Cone"},
        {"streetlamp", "Street Light"}, {"streetlight", "Street Light"},
        {"car", "Car"}, {"red", "Red"}, {"air", "Air"}, {"bike", "Bike"}, {"boat", "Boat"},
        {"bomb", "Bomb"}, {"book", "Book"}, {"flag", "Flag"}, {"fuel", "Fuel"}, {"hat", "Hat"},
        {"hook", "Hook"}, {"hose", "Hose"}, {"jet", "Jet"}, {"lock", "Lock"}, {"map", "Map"},
        {"mask", "Mask"}, {"pipe", "Pipe"}, {"pole", "Pole"}, {"pool", "Pool"}, {"rack", "Rack"},
        {"rail", "Rail"}, {"ramp", "Ramp"}, {"roof", "Roof"}, {"rope", "Rope"}, {"sand", "Sand"},
        {"ship", "Ship"}, {"shop", "Shop"}, {"sign", "Sign"}, {"tank", "Tank"}, {"tent", "Tent"},
        {"wall", "Wall"}, {"wheel", "Wheel"}, {"wire", "Wire"},
        {"dresser", "Dresser"}, {"flowers", "Flowers"}, {"ottoman", "Ottoman"},
        {"plinth", "Plinth"}, {"utensils", "Utensils"}, {"taps", "Taps"},
    };
    for (const auto& word : words) AddWord(word.first, word.second);
}

void BuildPrefixes() {
    const std::pair<const char*, const char*> rules[] = {
        {"prop_vend_soda_", "Soda Machine"},
        {"prop_vend_snak_", "Snack Machine"},
        {"prop_vend_water_", "Water Cooler"},
        {"prop_vend_coffe_", "Coffee Machine"},
        {"prop_vend_fags_", "Cigarette Machine"},
        {"prop_fleeca_atm", "Fleeca ATM"},
        {"prop_atm_", "ATM"},
        {"prop_news_disp_", "Newspaper Box"},
        {"prop_phonebox_", "Phone Booth"},
        {"prop_fire_hydrant_", "Fire Hydrant"},
        {"prop_gas_pump_", "Gas Pump"},
        {"prop_gas_airunit", "Air Pump"},
        {"prop_gas_tank_", "Gas Tank"},
        {"prop_vintage_pump", "Vintage Gas Pump"},
        {"prop_streetlight_", "Street Light"},
        {"prop_traffic_", "Traffic Light"},
        {"prop_busstop_", "Bus Stop"},
        {"prop_bus_stop_", "Bus Stop"},
        {"prop_dumpster_", "Dumpster"},
        {"prop_recyclebin_", "Recycle Bin"},
        {"prop_rub_binbag_", "Trash Bag"},
        {"prop_rub_", "Debris"},
        {"prop_bin_", "Trash Bin"},
        {"prop_postbox_", "Mailbox"},
        {"prop_parknmeter_", "Parking Meter"},
        {"prop_parkingpay", "Parking Meter"},
        {"prop_park_ticket_", "Parking Ticket Machine"},
        {"prop_parking_sign_", "Parking Sign"},
        {"prop_off_chair_", "Office Chair"},
        {"prop_skid_chair_", "Camping Chair"},
        {"prop_chair_", "Chair"},
        {"prop_picnictable_", "Picnic Table"},
        {"prop_table_", "Table"},
        {"prop_bench_", "Bench"},
        {"prop_roadcone", "Traffic Cone"},
        {"prop_mp_cone_", "Traffic Cone"},
        {"prop_bollard_", "Bollard"},
        {"prop_mp_barrier_", "Barrier"},
        {"prop_barrier_", "Barrier"},
        {"prop_fncconstruc_", "Construction Fence"},
        {"prop_fnclink_", "Chain Fence"},
        {"prop_fncwood_", "Wooden Fence"},
        {"prop_parasol_", "Parasol"},
        {"prop_patio_lounger", "Lounge Chair"},
        {"prop_gazebo_", "Gazebo"},
        {"prop_bbq_", "Barbecue"},
        {"prop_skid_tent_", "Tent"},
        {"prop_tv_", "Television"},
        {"prop_monitor_", "Monitor"},
        {"prop_laptop_", "Laptop"},
        {"prop_keyboard_", "Keyboard"},
        {"prop_mouse_", "Mouse"},
        {"prop_printer_", "Printer"},
        {"prop_pc_", "Computer"},
        {"prop_barrel_", "Barrel"},
        {"prop_crate_", "Crate"},
        {"prop_boxpile_", "Boxes"},
        {"prop_cardbordbox_", "Cardboard Box"},
        {"prop_cs_cardbox_", "Cardboard Box"},
        {"prop_cs_package_", "Package"},
        {"prop_pot_plant_", "Potted Plant"},
        {"prop_plant_", "Plant"},
        {"prop_bush_", "Bush"},
        {"prop_tree_", "Tree"},
        {"prop_palm_", "Palm"},
        {"prop_weed_", "Weed"},
        {"bkr_prop_weed_", "Weed"},
        {"prop_amb_beer_", "Beer"},
        {"prop_cs_beer_", "Beer"},
        {"prop_beer_", "Beer"},
        {"prop_wine_", "Wine"},
        {"prop_champ", "Champagne"},
        {"prop_coffee_", "Coffee"},
        {"prop_fib_coffee", "Coffee"},
        {"prop_food_", "Food"},
        {"prop_cs_burger_", "Burger"},
        {"prop_till_", "Cash Register"},
        {"prop_cash_case_", "Cash Case"},
        {"prop_cash_pile_", "Cash"},
        {"prop_money_bag_", "Money Bag"},
        {"prop_poly_bag_money", "Money Bag"},
        {"prop_security_case_", "Security Case"},
        {"prop_gun_case_", "Gun Case"},
        {"prop_box_guncase_", "Gun Case"},
        {"prop_idol_case_", "Display Case"},
        {"prop_gold_bar", "Gold Bar"},
        {"prop_gold_cont_", "Gold"},
        {"hei_prop_hei_cash_trolly_", "Cash Trolley"},
        {"hei_prop_heist_cash_pile", "Cash"},
        {"ch_prop_ch_cash_trolly_", "Cash Trolley"},
        {"ch_prop_gold_trolly_", "Gold Trolley"},
        {"vw_prop_casino_roulette_", "Roulette Table"},
        {"vw_prop_casino_slot_", "Slot Machine"},
        {"vw_prop_casino_blckjack_", "Blackjack Table"},
        {"prop_arcade_", "Arcade Machine"},
        {"prop_jukebox_", "Jukebox"},
        {"prop_pooltable_", "Pool Table"},
        {"prop_dart_", "Dartboard"},
        {"prop_speaker_", "Speaker"},
        {"prop_boombox_", "Boombox"},
        {"prop_portable_hifi_", "Radio"},
        {"prop_radio_", "Radio"},
        {"prop_el_guitar_", "Guitar"},
        {"prop_acc_guitar_", "Guitar"},
        {"prop_wall_light_", "Wall Light"},
        {"prop_ind_light_", "Industrial Light"},
        {"prop_oldlight_", "Light"},
        {"prop_toilet_", "Toilet"},
        {"prop_sink_", "Sink"},
        {"prop_fridge_", "Fridge"},
        {"v_res_fridgemod", "Fridge"},
        {"v_res_tre_fridge", "Fridge"},
        {"v_res_tre_bedside", "Bedside Table"},
        {"v_res_tre_bed", "Bed"},
        {"v_res_d_bed", "Bed"},
        {"v_res_lestersbed", "Bed"},
        {"v_res_msonbed", "Son Bed"},
        {"v_res_tre_sofa", "Sofa"},
        {"v_res_d_sofa", "Sofa"},
        {"v_res_j_sofa", "Sofa"},
        {"v_res_mp_sofa", "Sofa"},
        {"v_res_tt_sofa", "Sofa"},
        {"v_res_r_sofa", "Sofa"},
        {"v_res_fh_diningtable", "Dining Table"},
        {"v_res_fh_coftable", "Coffee Table"},
        {"v_corp_officedesk", "Office Desk"},
        {"v_corp_deskset", "Office Desk"},
        {"prop_office_desk_", "Office Desk"},
        {"v_corp_offchair", "Office Chair"},
        {"v_corp_bk_chair", "Office Chair"},
        {"v_corp_cd_chair", "Office Chair"},
        {"v_ret_gc_cashreg", "Cash Register"},
        {"prop_sign_freeway", "Freeway Sign"},
        {"prop_sign_interstate_", "Highway Sign"},
        {"prop_sign_road_", "Road Sign"},
        {"prop_sign_", "Sign"},
        {"prop_facgate_", "Gate"},
        {"prop_gate_", "Gate"},
        {"prop_ld_jail_door", "Jail Door"},
        {"prop_door_", "Door"},
    };
    g_prefixes.clear();
    g_prefixes.reserve(sizeof(rules) / sizeof(rules[0]));
    for (const auto& rule : rules) g_prefixes.emplace_back(rule.first, rule.second);
    std::sort(g_prefixes.begin(), g_prefixes.end(), [](const auto& a, const auto& b) {
        return a.first.size() > b.first.size();
    });
}

int LoadExtraFile(const std::wstring& directory) {
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.models.txt";
    std::ifstream in(path);
    if (!in) {
        modlog::Write("no ObjectLabel.models.txt, using the built-in names");
        return 0;
    }
    int added = 0;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) {
            first = false;
            if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        const auto comment = line.find('#');
        if (comment != std::string::npos) line.resize(comment);
        const auto slashes = line.find("//");
        if (slashes != std::string::npos) line.resize(slashes);
        line = Trim(line);
        if (line.empty() || line[0] == ';') continue;
        std::string spawn;
        std::string english;
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            spawn = line;
        } else {
            spawn = line.substr(0, eq);
            english = line.substr(eq + 1);
        }
        Add(std::move(spawn), std::move(english));
        ++added;
    }
    return added;
}

bool ParseHash(const std::string& text, unsigned int& hash) {
    std::string token = Lower(Trim(text));
    if (token.empty()) return false;
    int base = 10;
    const char* digits = token.c_str();
    if (token.size() > 2 && token[0] == '0' && token[1] == 'x') {
        base = 16;
        digits += 2;
    } else {
        for (unsigned char c : token) {
            if (c >= 'a' && c <= 'f') {
                base = 16;
                break;
            }
            if (c < '0' || c > '9') return false;
        }
    }
    if (*digits == '\0') return false;
    char* end = nullptr;
    const unsigned long value = std::strtoul(digits, &end, base);
    if (!end || *end != '\0') return false;
    hash = static_cast<unsigned int>(value);
    return true;
}

// Fills hashes the catalogs do not already name. Existing labels stay as they are.
int LoadHashFile(const std::wstring& directory) {
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.hash.txt";
    std::ifstream in(path);
    if (!in) return 0;
    int added = 0;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) {
            first = false;
            if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        const auto comment = line.find('#');
        if (comment != std::string::npos) line.resize(comment);
        line = Trim(line);
        if (line.empty() || line[0] == ';') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        unsigned int hash = 0;
        if (!ParseHash(line.substr(0, eq), hash)) continue;
        std::string english = Trim(line.substr(eq + 1));
        if (english.empty()) continue;
        if (t_build->names.find(hash) != t_build->names.end()) continue;
        char hex[16];
        std::snprintf(hex, sizeof(hex), "0x%08X", hash);
        t_build->names[hash] = StoredName{hex, std::move(english)};
        ++added;
    }
    if (added > 0) modlog::Write("hash names " + std::to_string(added));
    return added;
}

bool ParsePlacePoint(const std::string& text, float& x, float& y, float& z) {
    std::string body = text;
    for (char& c : body) {
        if (c == ',') c = ' ';
    }
    const char* cursor = body.c_str();
    char* end = nullptr;
    x = std::strtof(cursor, &end);
    if (end == cursor) return false;
    cursor = end;
    y = std::strtof(cursor, &end);
    if (end == cursor) return false;
    cursor = end;
    z = std::strtof(cursor, &end);
    if (end == cursor) return false;
    while (*end && std::isspace(static_cast<unsigned char>(*end))) ++end;
    return *end == '\0';
}

int LoadPlacesFile(const std::wstring& directory) {
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.places.txt";
    std::ifstream in(path);
    if (!in) return 0;
    int added = 0;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) {
            first = false;
            if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        const auto comment = line.find('#');
        if (comment != std::string::npos) line.resize(comment);
        line = Trim(line);
        if (line.empty() || line[0] == ';') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (!ParsePlacePoint(line.substr(0, eq), x, y, z)) continue;
        std::string title = Trim(line.substr(eq + 1));
        if (title.empty()) continue;
        t_build->places.push_back(StoredPlace{x, y, z, std::move(title)});
        ++added;
    }
    if (added > 0) modlog::Write("extra places " + std::to_string(added));
    return added;
}

#include "catalog_props.inl"
#include "catalog_vehicles.inl"
#include "catalog_peds.inl"
#include "catalog_data.inl"
#include "catalog_spots.inl"
#include "catalog_world.inl"

const SpotCell* FindIn(const SpotCell* begin, const SpotCell* end, int key) {
    const SpotCell* it = std::lower_bound(begin, end, key, [](const SpotCell& cell, int want) {
        return cell.key < want;
    });
    if (it == end || it->key != key) return nullptr;
    return it;
}

const SpotCell* FindCell(int key) {
    return FindIn(kSpotCells, kSpotCells + sizeof(kSpotCells) / sizeof(kSpotCells[0]), key);
}

bool FindPlacement(float x, float y, float z, const char*& model) {
    const int ix = static_cast<int>(std::floor(x / 64.0f));
    const int iy = static_cast<int>(std::floor(y / 64.0f));
    float best = 0.64f;
    int found = -1;
    for (int ox = -1; ox <= 1; ++ox) {
        for (int oy = -1; oy <= 1; ++oy) {
            const int key = ((ix + ox + 512) << 16) | ((iy + oy + 512) & 0xFFFF);
            const SpotCell* cell = FindCell(key);
            if (!cell) continue;
            const int last = cell->begin + cell->count;
            for (int i = cell->begin; i < last; ++i) {
                const float dx = kSpots[i].x - x;
                const float dy = kSpots[i].y - y;
                const float dz = kSpots[i].z - z;
                const float dist2 = dx * dx + dy * dy + dz * dz;
                if (dist2 < best) {
                    best = dist2;
                    found = static_cast<int>(kSpots[i].name);
                }
            }
        }
    }
    if (found < 0 || found >= static_cast<int>(sizeof(kSpotNames) / sizeof(kSpotNames[0]))) return false;
    model = kSpotNames[found];
    return model != nullptr && model[0] != '\0';
}

int CellKey(float x, float y, int ox, int oy) {
    const int ix = static_cast<int>(std::floor(x / 64.0f));
    const int iy = static_cast<int>(std::floor(y / 64.0f));
    return ((ix + ox + 512) << 16) | ((iy + oy + 512) & 0xFFFF);
}

const char* FactText(unsigned int hash) {
    const FactEntry* begin = kFacts;
    const FactEntry* end = kFacts + sizeof(kFacts) / sizeof(kFacts[0]);
    const FactEntry* it = std::lower_bound(begin, end, hash, [](const FactEntry& entry, unsigned int want) {
        return entry.hash < want;
    });
    if (it == end || it->hash != hash) return nullptr;
    if (it->text >= sizeof(kFactTexts) / sizeof(kFactTexts[0])) return nullptr;
    return kFactTexts[it->text];
}

const char* ZoneTitle(float x, float y, float z) {
    const char* best = nullptr;
    float bestVolume = 0.0f;
    const int count = static_cast<int>(sizeof(kZones) / sizeof(kZones[0]));
    for (int i = 0; i < count; ++i) {
        const ZoneBox& box = kZones[i];
        if (x < box.x0 || x > box.x1 || y < box.y0 || y > box.y1 || z < box.z0 || z > box.z1) continue;
        const float volume = (box.x1 - box.x0) * (box.y1 - box.y0) * (box.z1 - box.z0);
        if (best && volume >= bestVolume) continue;
        if (box.name >= sizeof(kZoneNames) / sizeof(kZoneNames[0])) continue;
        best = kZoneNames[box.name];
        bestVolume = volume;
    }
    return best && best[0] ? best : nullptr;
}

int GatherPlaces(float x, float y, float z, float radius, PlaceMark* out, int cap) {
    if (!out || cap <= 0 || !(radius > 0.0f)) return 0;
    const float limit = radius * radius;
    int count = 0;
    auto consider = [&](float px, float py, float pz, const char* title) {
        if (!title || !title[0]) return;
        if (std::strstr(title, "Subway") || std::strstr(title, "Metro")) return;
        const float dx = px - x;
        const float dy = py - y;
        const float dz = pz - z;
        const float dist2 = dx * dx + dy * dy + dz * dz;
        if (dist2 > limit) return;
        if (count < cap) {
            out[count] = PlaceMark{px, py, pz, title};
            ++count;
            return;
        }
        int far = 0;
        float farDist = -1.0f;
        for (int n = 0; n < count; ++n) {
            const float ex = out[n].x - x;
            const float ey = out[n].y - y;
            const float ez = out[n].z - z;
            const float ed = ex * ex + ey * ey + ez * ez;
            if (ed > farDist) {
                farDist = ed;
                far = n;
            }
        }
        if (dist2 < farDist) out[far] = PlaceMark{px, py, pz, title};
    };
    for (int ox = -1; ox <= 1; ++ox) {
        for (int oy = -1; oy <= 1; ++oy) {
            const SpotCell* cell = FindIn(kPlaceCells, kPlaceCells + sizeof(kPlaceCells) / sizeof(kPlaceCells[0]),
                                          CellKey(x, y, ox, oy));
            if (!cell) continue;
            const int last = cell->begin + cell->count;
            for (int i = cell->begin; i < last; ++i) {
                if (kPlaces[i].name >= sizeof(kPlaceNames) / sizeof(kPlaceNames[0])) continue;
                consider(kPlaces[i].x, kPlaces[i].y, kPlaces[i].z, kPlaceNames[kPlaces[i].name]);
            }
        }
    }
    if (g_table) {
        for (const StoredPlace& place : g_table->places) {
            consider(place.x, place.y, place.z, place.title.c_str());
        }
    }
    std::sort(out, out + count, [x, y, z](const PlaceMark& a, const PlaceMark& b) {
        const float ax = a.x - x;
        const float ay = a.y - y;
        const float az = a.z - z;
        const float bx = b.x - x;
        const float by = b.y - y;
        const float bz = b.z - z;
        return ax * ax + ay * ay + az * az < bx * bx + by * by + bz * bz;
    });
    return count;
}

const char* RadioAt(float x, float y, float z, float radius) {
    if (!(radius > 0.0f)) return nullptr;
    float best = radius * radius;
    int found = -1;
    for (int ox = -1; ox <= 1; ++ox) {
        for (int oy = -1; oy <= 1; ++oy) {
            const SpotCell* cell = FindIn(kRadioCells, kRadioCells + sizeof(kRadioCells) / sizeof(kRadioCells[0]),
                                          CellKey(x, y, ox, oy));
            if (!cell) continue;
            const int last = cell->begin + cell->count;
            for (int i = cell->begin; i < last; ++i) {
                const float dx = kRadios[i].x - x;
                const float dy = kRadios[i].y - y;
                const float dz = kRadios[i].z - z;
                const float dist2 = dx * dx + dy * dy + dz * dz;
                if (dist2 >= best) continue;
                best = dist2;
                found = static_cast<int>(kRadios[i].name);
            }
        }
    }
    if (found < 0 || found >= static_cast<int>(sizeof(kRadioNames) / sizeof(kRadioNames[0]))) return nullptr;
    const char* station = kRadioNames[found];
    return station && station[0] ? station : nullptr;
}

}  // namespace

namespace names {

unsigned int Hash(std::string_view text) { return Joaat(text); }

void PrepareRules() {
    if (g_rulesReady) return;
    BuildWords();
    BuildPrefixes();
    g_rulesReady = true;
}

std::shared_ptr<const Table> Build(const std::wstring& directory, std::shared_ptr<const dict::Table> words) {
    auto table = std::make_shared<Table>();
    t_build = table.get();
    t_dict = words.get();
    AddList(kProps, sizeof(kProps) / sizeof(kProps[0]));
    AddPairs(kPropEnglish, sizeof(kPropEnglish) / sizeof(kPropEnglish[0]));
    AddPairs(kVehicles, sizeof(kVehicles) / sizeof(kVehicles[0]));
    AddPairs(kPeds, sizeof(kPeds) / sizeof(kPeds[0]));
    AddPairs(kDataNamed, sizeof(kDataNamed) / sizeof(kDataNamed[0]));
    AddList(kDataObjects, sizeof(kDataObjects) / sizeof(kDataObjects[0]));
    const int extra = LoadExtraFile(directory);
    LoadHashFile(directory);
    LoadPlacesFile(directory);
    t_build = nullptr;
    t_dict = nullptr;
    modlog::Write("loaded " + std::to_string(table->names.size()) + " names, file entries " +
                  std::to_string(extra));
    return table;
}

void Install(std::shared_ptr<const Table> table) {
    if (table) g_table = std::move(table);
}

std::shared_ptr<const Table> Current() { return g_table; }

int Size(const Table& table) { return static_cast<int>(table.names.size()); }

int Load(const std::wstring& directory) {
    PrepareRules();
    auto table = Build(directory, dict::Current());
    const int size = Size(*table);
    Install(std::move(table));
    return size;
}

ObjectName Resolve(unsigned int hash) {
    ObjectName result;
    const auto it = g_table->names.find(hash);
    if (it == g_table->names.end()) return result;
    if (IsLodName(it->second.spawn)) {
        result.skip = true;
        return result;
    }
    result.known = true;
    result.title = it->second.english;
    result.model = it->second.spawn;
    return result;
}

ObjectName Nearby(float x, float y, float z) {
    const char* model = nullptr;
    if (!FindPlacement(x, y, z, model)) return {};
    return Resolve(Hash(model));
}

const char* Fact(unsigned int hash) { return FactText(hash); }

const char* Zone(float x, float y, float z) { return ZoneTitle(x, y, z); }

const char* PlaceNear(float x, float y, float z, float radius) {
    PlaceMark mark;
    if (GatherPlaces(x, y, z, radius, &mark, 1) != 1) return nullptr;
    return mark.title;
}

const char* Station(float x, float y, float z, float radius) { return RadioAt(x, y, z, radius); }

int CollectPlaces(float x, float y, float z, float radius, PlaceMark* out, int cap) {
    return GatherPlaces(x, y, z, radius, out, cap);
}

bool HasWord(const char* title, const char* word) {
    return title && word && std::strstr(title, word) != nullptr;
}

bool VanillaMapPlace(const char* title) {
    if (!title || !title[0]) return false;
    if (HasWord(title, "Michael") || HasWord(title, "Franklin") || HasWord(title, "Trevor")) return true;
    return std::strcmp(title, "Ammu-Nation") == 0 || std::strcmp(title, "Los Santos Customs") == 0 ||
           std::strcmp(title, "Barber") == 0 || std::strcmp(title, "Hairdresser") == 0 ||
           std::strcmp(title, "Tattoo Shop") == 0 || std::strcmp(title, "Ponsonbys") == 0 ||
           std::strcmp(title, "Suburban") == 0 || std::strcmp(title, "Discount Store") == 0;
}

bool IsMapPlace(const char* title) {
    if (!title || !title[0]) return false;
    if (HasWord(title, "Casino") || HasWord(title, "Garage")) {
        return true;
    }
    return HasWord(title, "Hospital") || HasWord(title, "Medical") || HasWord(title, "Bay Care") ||
           std::strcmp(title, "Sheriff") == 0 ||
           std::strcmp(title, "Fire Department") == 0 || std::strcmp(title, "Heist Police") == 0 ||
           std::strcmp(title, "Police") == 0 || std::strcmp(title, "Police Station") == 0 ||
           std::strcmp(title, "24/7") == 0 || std::strcmp(title, "Gas Station") == 0 ||
           std::strcmp(title, "Farmhouse") == 0 || std::strcmp(title, "Ranch") == 0 ||
           std::strcmp(title, "Apartment") == 0 || std::strcmp(title, "Motel") == 0 ||
           std::strcmp(title, "Mansion") == 0 || std::strcmp(title, "Warehouse") == 0 ||
           std::strcmp(title, "Lockup") == 0 || std::strcmp(title, "Car Park") == 0 ||
           HasWord(title, "Meth");
}

int GatherMapPlaces(PlaceMark* out, int cap) {
    if (!out || cap <= 0) return 0;
    int count = 0;
    auto add = [&](float x, float y, float z, const char* title, bool user) {
        if (count >= cap || !title || !title[0] || VanillaMapPlace(title)) return;
        if (HasWord(title, "Subway") || HasWord(title, "Metro")) return;
        if (!user && !IsMapPlace(title)) return;
        out[count] = PlaceMark{x, y, z, title};
        ++count;
    };
    const int spots = static_cast<int>(sizeof(kPlaces) / sizeof(kPlaces[0]));
    for (int i = 0; i < spots; ++i) {
        if (kPlaces[i].name >= sizeof(kPlaceNames) / sizeof(kPlaceNames[0])) continue;
        add(kPlaces[i].x, kPlaces[i].y, kPlaces[i].z, kPlaceNames[kPlaces[i].name], false);
    }
    if (g_table) {
        for (const StoredPlace& place : g_table->places) {
            add(place.x, place.y, place.z, place.title.c_str(), true);
        }
    }
    return count;
}

int CollectMapPlaces(PlaceMark* out, int cap) { return GatherMapPlaces(out, cap); }

}  // namespace names
