#include "config.hpp"
#include "dict.hpp"
#include "fav.hpp"
#include "gap.hpp"
#include "highlight.hpp"
#include "ignore.hpp"
#include "log.hpp"
#include "names.hpp"
#include "speechmatch.hpp"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace {

int g_failed = 0;

void Expect(bool ok, const std::string& message) {
    if (ok) return;
    ++g_failed;
    std::cerr << "FAIL " << message << '\n';
}

std::filesystem::path MakeWorkspace() {
    const auto root = std::filesystem::temp_directory_path() / "objectlabel-test";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

void WriteFile(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out(path, std::ios::out | std::ios::trunc);
    out << text;
}

std::wstring Wide(const std::filesystem::path& path) {
    return path.wstring();
}

void TestNames(const std::filesystem::path& dir) {
    WriteFile(dir / "ObjectLabel.dict.txt",
              "fire\tn\t/faɪə/\t火\n"
              "escape\tn\t/ɪˈskeɪp/\t逃跑\n");
    dict::Load(Wide(dir));
    std::string models =
        "prop_bench_01a = Park Bench\n"
        "prop_custom_lamp_01a\n"
        "prop_fireescape\n"
        "prop_skip_lod = Hidden\n"
        "# comment\n"
        "\n";
    std::filesystem::path shipped;
    for (const char* candidate : {"ObjectLabel.models.txt", "../ObjectLabel.models.txt", "../../ObjectLabel.models.txt"}) {
        if (std::filesystem::exists(candidate)) {
            shipped = candidate;
            break;
        }
    }
    Expect(!shipped.empty(), "shipped ObjectLabel.models.txt is readable");
    if (!shipped.empty()) {
        std::ifstream in(shipped);
        models.append(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    WriteFile(dir / "ObjectLabel.models.txt", models);

    const int count = names::Load(Wide(dir));
    Expect(count > 100, "built-in catalog loaded, count=" + std::to_string(count));

    const ObjectName bench = names::Resolve(names::Hash("prop_bench_01a"));
    Expect(bench.known, "bench is known");
    Expect(bench.title == "Bench", "bench title is Bench, got " + bench.title);
    Expect(bench.model == "prop_bench_01a", "bench model id");

    const ObjectName bin = names::Resolve(names::Hash("PROP_BIN_01A"));
    Expect(bin.known && bin.title == "Bin", "bin title is Bin, got " + bin.title);

    const ObjectName adder = names::Resolve(names::Hash("adder"));
    Expect(adder.known && adder.title == "Adder", "adder title, got " + adder.title);

    const ObjectName aleutian = names::Resolve(names::Hash("aleutian"));
    Expect(aleutian.known && aleutian.title == "Aleutian", "aleutian title, got " + aleutian.title);

    const ObjectName pistol = names::Resolve(names::Hash("W_PI_PISTOL"));
    Expect(pistol.known && pistol.title == "Pistol", "pistol title, got " + pistol.title);

    const ObjectName stand = names::Resolve(names::Hash("prop_hotdogstand_01"));
    Expect(stand.known && stand.title == "Hot Dog Stand", "hot dog stand, got " + stand.title);

    const ObjectName broom = names::Resolve(names::Hash("prop_tool_broom"));
    Expect(broom.known && broom.title == "Broom", "broom title, got " + broom.title);

    const ObjectName boar = names::Resolve(names::Hash("a_c_boar_02"));
    Expect(boar.known && boar.title == "Boar", "boar title, got " + boar.title);

    const ObjectName chop = names::Resolve(names::Hash("a_c_chop"));
    Expect(chop.known && chop.title == "Chop", "chop title, got " + chop.title);

    const ObjectName freemode = names::Resolve(names::Hash("mp_m_freemode_01"));
    Expect(freemode.known && freemode.title == "Online Male Character", "freemode title, got " + freemode.title);

    const ObjectName michael = names::Resolve(names::Hash("player_zero"));
    Expect(michael.known && michael.title == "Michael De Santa", "michael title, got " + michael.title);

    const ObjectName custom = names::Resolve(names::Hash("prop_custom_lamp_01a"));
    Expect(custom.known && custom.title == "Custom Lamp", "custom title, got " + custom.title);

    const ObjectName escape = names::Resolve(names::Hash("prop_fireescape"));
    Expect(escape.known && escape.title == "Fire Escape", "split model id, got " + escape.title);

    const ObjectName turnstyle = names::Resolve(names::Hash("prop_turnstyle_01"));
    Expect(turnstyle.known && turnstyle.title == "Turnstile", "turnstyle title, got " + turnstyle.title);

    const ObjectName elecbox = names::Resolve(names::Hash("prop_elecbox_17_cr"));
    Expect(elecbox.known && elecbox.title == "Electrical Box", "elecbox title, got " + elecbox.title);
    const ObjectName grapes = names::Resolve(names::Hash("ch1_04b_vinegrapes_01"));
    Expect(grapes.known && grapes.title == "Vine Grapes", "vine grapes title, got " + grapes.title);
    const ObjectName pistolMk = names::Resolve(names::Hash("w_pi_pistolmk2_camo1"));
    Expect(pistolMk.known && pistolMk.title == "Pistol Mk II Camo", "pistol mk title, got " + pistolMk.title);
    const ObjectName block = names::Resolve(names::Hash("ar_prop_ar_bblock_huge_01"));
    Expect(block.known && block.title == "Huge Barrier Block", "barrier block title, got " + block.title);
    const ObjectName yacht = names::Resolve(names::Hash("sum_mpapyacht_bar1_shell"));
    Expect(yacht.known && yacht.title == "Bar Room", "yacht title, got " + yacht.title);
    const ObjectName code = names::Resolve(names::Hash("apa_mp_apa_y1_l1a"));
    Expect(!code.known, "map code stays unlabeled");

    const ObjectName lod = names::Resolve(names::Hash("prop_skip_lod"));
    Expect(lod.skip && !lod.known, "lod models are skipped");

    const ObjectName missing = names::Resolve(names::Hash("not_a_real_prop_zz"));
    Expect(!missing.known && !missing.skip, "unknown hash stays unknown");

    const ObjectName nowhere = names::Nearby(0.0f, 0.0f, 5000.0f);
    Expect(!nowhere.known, "empty sky stays unknown");

    const char* airport = names::Zone(-600.0f, -2400.0f, 40.0f);
    Expect(airport && std::string(airport) == "Los Santos International Airport",
           std::string("airport zone, got ") + (airport ? airport : "null"));

    const char* garage = names::PlaceNear(-814.3945f, 183.2831f, 71.48192f, 5.0f);
    Expect(garage && std::string(garage) == "Michael - Beverly Hills",
           std::string("michael garage, got ") + (garage ? garage : "null"));

    const char* shop = names::PlaceNear(27.248524f, -1343.679f, 28.49696f, 5.0f);
    Expect(shop && std::string(shop) == "24/7", std::string("shop, got ") + (shop ? shop : "null"));

    const char* adderFact = names::Fact(names::Hash("adder"));
    Expect(adderFact && std::string(adderFact).find("Truffade") != std::string::npos &&
               std::string(adderFact).find("Super") != std::string::npos,
           std::string("adder fact, got ") + (adderFact ? adderFact : "null"));

    const char* boarFact = names::Fact(names::Hash("a_c_boar"));
    Expect(boarFact && std::string(boarFact) == "Animal",
           std::string("boar fact, got ") + (boarFact ? boarFact : "null"));

    const ObjectName tower = names::Resolve(names::Hash("ch2_03_radio_tower_01"));
    Expect(tower.known && tower.title == "Radio Tower", "radio tower, got " + tower.title);

    const ObjectName antenna = names::Resolve(names::Hash("sc1_23_antenna"));
    Expect(antenna.known && antenna.title == "Antenna", "antenna, got " + antenna.title);

    WriteFile(dir / "ObjectLabel.models.txt", "prop_bench_01a = Reloaded Bench\n");
    auto rebuilt = names::Build(Wide(dir), dict::Current());
    Expect(names::Resolve(names::Hash("prop_bench_01a")).title != "Reloaded Bench",
           "a build is not visible before it is installed");
    names::Install(rebuilt);
    const ObjectName reloaded = names::Resolve(names::Hash("prop_bench_01a"));
    Expect(reloaded.known && reloaded.title == "Reloaded Bench", "reloaded title, got " + reloaded.title);
    const ObjectName stillAtm = names::Resolve(names::Hash("prop_atm_02"));
    Expect(stillAtm.known && stillAtm.title == "ATM", "built-in names survive a reload, got " + stillAtm.title);
}

void TestDict(const std::filesystem::path& dir) {
    WriteFile(dir / "ObjectLabel.dict.txt",
              "# comment\n"
              "bench\tn\t/bɛntʃ/\t长凳\n"
              "dog\tn\t/dɒɡ/\t狗\n"
              "door\tn\t/dɒ:/\t门\n");
    WriteFile(dir / "ObjectLabel.levels.txt",
              "# levels\n"
              "bench\tn\tA1\n"
              "door\tn\tA2\n"
              "door\tv\tB1\n"
              "dog\tv\tB2\n");
    Expect(dict::Load(Wide(dir)) == 3, "dictionary loads three words");
    const Gloss bench = dict::Lookup("Bench");
    Expect(bench.found && bench.pos == "n" && bench.phonetic == "/bɛntʃ/" && bench.chinese == "长凳" &&
               bench.level == "A1",
           "bench gloss, got " + bench.level + " " + bench.pos + " " + bench.chinese);
    const Gloss door = dict::Lookup("door");
    Expect(door.level == "A2", "door uses the noun level, got " + door.level);
    const Gloss dog = dict::Lookup("dog");
    Expect(dog.level == "B2", "dog falls back to another part of speech, got " + dog.level);
    const Gloss missing = dict::Lookup("zzzznotaword");
    Expect(!missing.found && missing.level.empty(), "unknown word stays missing");
    WriteFile(dir / "ObjectLabel.items.txt",
              "chain-link gate\tn\t/tʃeɪn lɪŋk ɡeɪt/\t铁丝网大门\n"
              "chain-link fence\tn\t/tʃeɪn lɪŋk fens/\t铁丝网围栏\n");
    Expect(dict::Load(Wide(dir)) == 5, "item names load beside the dictionary");
    const Gloss gate = dict::LookupItem("Chain-Link Gate");
    Expect(gate.found && gate.chinese == "铁丝网大门", "hyphenated gate matches the item name");
    const Gloss fence = dict::LookupItem("Chain Link Fence");
    Expect(fence.found && fence.chinese == "铁丝网围栏", "spaced fence matches the hyphenated item name");
    Expect(!dict::LookupItem("Bench").found, "dictionary words stay out of the item table");
    WriteFile(dir / "ObjectLabel.items.txt",
              "bench\tn\t/bentʃ/\t物品长凳\n"
              "chain-link gate\tn\t/tʃeɪn lɪŋk ɡeɪt/\t铁丝网大门\n");
    Expect(dict::Load(Wide(dir)) == 4, "item names reload");
    const Gloss itemBench = dict::LookupItem("Bench");
    const Gloss dictBench = dict::Lookup("Bench");
    Expect(itemBench.found && itemBench.chinese == "物品长凳", "original name reads ObjectLabel.items.txt");
    Expect(dictBench.found && dictBench.chinese == "长凳", "word lookup still uses the dictionary");
}

void TestFavorites(const std::filesystem::path& dir) {
    Expect(fav::Load(Wide(dir)) == 0, "favorites start empty");
    Favorite bench;
    bench.word = "Bench";
    bench.level = "A1";
    bench.pos = "n";
    bench.phonetic = "/bɛntʃ/";
    bench.chinese = "长凳";
    bench.object = "Park Bench";
    Expect(fav::Add(bench) == 1, "first favorite is stored");
    Expect(fav::Add(bench) == 0, "the same word is not stored twice");
    Expect(fav::Has("bench") && fav::Count() == 1, "favorite can be found");
    std::string body;
    {
        std::ifstream saved(dir / "ObjectLabel.favorites.csv");
        body.assign(std::istreambuf_iterator<char>(saved), std::istreambuf_iterator<char>());
    }
    Expect(body.find("bench") != std::string::npos && body.find("A1") != std::string::npos &&
               body.find("长凳") != std::string::npos,
           "export file contains the word");
    Expect(fav::Load(Wide(dir)) == 1 && fav::Has("Bench"), "export file loads again");
    Expect(fav::Change({}, {"bench"}), "favorite can be removed");
    Expect(!fav::Has("bench") && fav::Count() == 0, "removed favorite is gone");
    Expect(fav::Load(Wide(dir)) == 0, "removed favorite stays gone after reload");
}

void TestIgnore(const std::filesystem::path& dir) {
    WriteFile(dir / "ObjectLabel.ignore.txt",
              "# keep this comment\n"
              "bench\n"
              "chain link gate\n");
    Expect(ignore::Load(Wide(dir)) == 2, "ignore list loads two names");
    Expect(ignore::Hides("Bench") && ignore::Hides("Chain-Link Gate"), "ignored names stay hidden");
    Expect(!ignore::Hides("Park Bench") && !ignore::Hides("Patio Lounger Table"),
           "a single ignored word does not hide a longer name");
    Expect(ignore::Remove("Chain-Link Gate") == 1, "ignored phrase can be restored");
    Expect(!ignore::Hides("Chain-Link Gate") && ignore::Hides("Bench"), "restore only lifts that name");
    Expect(ignore::Load(Wide(dir)) == 1 && ignore::Hides("Bench"), "restored ignore list reloads");
    std::ifstream in(dir / "ObjectLabel.ignore.txt");
    std::string body((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Expect(body.find("# keep this comment") != std::string::npos && body.find("chain link gate") == std::string::npos,
           "ignore file keeps comments and drops the restored name");
}

void TestHighlight(const std::filesystem::path& dir) {
    WriteFile(dir / "ObjectLabel.highlight.txt",
              "# keep\n"
              "bench\n"
              "chain link gate\n");
    Expect(highlight::Load(Wide(dir)) == 2, "highlight list loads two names");
    Expect(highlight::Has("Bench") && highlight::Has("Chain-Link Gate"), "listed names are highlighted");
    Expect(!highlight::Has("Park Bench") && !highlight::Has("Patio Lounger Table"),
           "a single listed word does not highlight a longer name");
    Expect(highlight::Remove("Chain-Link Gate") == 1 && !highlight::Has("Chain-Link Gate"),
           "highlight name can be removed");
    Expect(highlight::Add("Patio Lounger Table") == 1 && highlight::Has("Patio Lounger Table"),
           "whole name can be added");
    Expect(highlight::Load(Wide(dir)) == 2 && highlight::Has("Bench"), "highlight list reloads");
}

void TestGap() {
    // Touching the face of a 1.6 m wide prop: origin is 0.8 m from the center plus the body radius.
    const float touching = SurfaceGap(1.10f, 0.0f, 0.0f, -0.80f, -0.40f, -0.50f, 0.80f, 0.40f, 0.50f);
    Expect(touching == 0.0f, "contact distance is 0, got " + std::to_string(touching));

    // Same prop, standing 1 m clear of the surface. Old center distance would read about 2.1 m.
    const float clear = SurfaceGap(2.10f, 0.0f, 0.0f, -0.80f, -0.40f, -0.50f, 0.80f, 0.40f, 0.50f);
    Expect(clear > 0.95f && clear < 1.05f, "one meter of clearance, got " + std::to_string(clear));
}

void TestConfig(const std::filesystem::path& dir) {
    WriteFile(dir / "ObjectLabel.ini",
              "enabled=no\n"
              "distance=1\n"
              "max_labels=99\n"
              "filter=9\n"
              "show_model_id=off\n"
              "show_distance=0\n"
              "show_unknown=false\n");

    config::Load(Wide(dir));
    const Settings& settings = config::Get();
    Expect(!settings.enabled, "enabled parses no");
    Expect(settings.distance == 1.0f, "distance clamps to 1");
    Expect(settings.maxLabels == 99, "max labels keeps the configured count");
    Expect(settings.filter == 0, "bad filter falls back to props");
    Expect(!settings.showModelId && !settings.showDistance && !settings.showUnknown,
           "bool flags parse off");

    WriteFile(dir / "ObjectLabel.ini",
              "distance=80\n"
              "max_distance=40\n"
              "max_labels=99\n"
              "max_labels_limit=20\n");
    config::Load(Wide(dir));
    Expect(config::Get().distance == 40.0f, "distance respects max_distance");
    Expect(config::Get().maxLabels == 20, "max labels respects max_labels_limit");

    config::Get().enabled = true;
    config::Get().distance = 12.5f;
    config::Save();
    config::Load(Wide(dir));
    Expect(config::Get().enabled, "saved enabled flag reloads");
    Expect(config::Get().distance > 12.0f && config::Get().distance < 13.0f, "saved distance reloads");
    Expect(config::Get().asr == "auto", "missing asr stays auto");

    WriteFile(dir / "ObjectLabel.ini", "asr=whisper\n");
    config::Load(Wide(dir));
    Expect(config::Get().asr == "whisper", "asr=whisper is kept");
    WriteFile(dir / "ObjectLabel.ini", "asr=sensevoice\n");
    config::Load(Wide(dir));
    Expect(config::Get().asr == "sensevoice", "asr=sensevoice is kept");
    WriteFile(dir / "ObjectLabel.ini", "asr=nova-3\n");
    config::Load(Wide(dir));
    Expect(config::Get().asr == "deepgram", "asr=nova-3 maps to deepgram");
    WriteFile(dir / "ObjectLabel.ini", "asr=qwen3-asr\n");
    config::Load(Wide(dir));
    Expect(config::Get().asr == "qwen3", "asr=qwen3-asr maps to qwen3");
    WriteFile(dir / "ObjectLabel.ini", "asr=sapi\n");
    config::Load(Wide(dir));
    Expect(config::Get().asr == "windows", "asr=sapi maps to windows");
    config::Get().asr = "parakeet";
    config::Save();
    config::Load(Wide(dir));
    Expect(config::Get().asr == "parakeet", "saved asr reloads");
}

}  // namespace

int main() {
    const auto dir = MakeWorkspace();
    modlog::Open(Wide(dir));
    TestNames(dir);
    TestDict(dir);
    TestFavorites(dir);
    TestIgnore(dir);
    TestHighlight(dir);
    TestGap();
    TestConfig(dir);
    Expect(speechmatch::Accept("a bench", "Bench", {}), "article does not fail bench");
    Expect(speechmatch::Accept("A T M", "ATM", {}), "spelled letters match ATM");
    Expect(speechmatch::Accept("benches", "Bench", {}), "plural matches bench");
    Expect(speechmatch::Accept("it's a park bench", "Park Bench", {}), "phrase can contain the name");
    Expect(!speechmatch::Accept("beach", "Bench", {"Bench", "Beach"}), "near word stays wrong");
    Expect(speechmatch::Snap("a trash bin", {"Trash Bin", "Bench"}) == "Trash Bin",
           "catalog snap picks trash bin");
    if (g_failed != 0) {
        std::cerr << g_failed << " check(s) failed\n";
        return 1;
    }
    std::cout << "objectlabel tests passed\n";
    return 0;
}
