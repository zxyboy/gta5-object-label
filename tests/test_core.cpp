#include "config.hpp"
#include "dict.hpp"
#include "fav.hpp"
#include "gap.hpp"
#include "log.hpp"
#include "names.hpp"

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
    WriteFile(dir / "ObjectLabel.models.txt",
              "prop_bench_01a = Park Bench\n"
              "prop_custom_lamp_01a\n"
              "prop_fireescape\n"
              "prop_skip_lod = Hidden\n"
              "# comment\n"
              "\n");

    const int count = names::Load(Wide(dir));
    Expect(count > 100, "built-in catalog loaded, count=" + std::to_string(count));

    const ObjectName bench = names::Resolve(names::Hash("prop_bench_01a"));
    Expect(bench.known, "bench is known");
    Expect(bench.title == "Park Bench", "bench title is Park Bench, got " + bench.title);
    Expect(bench.model == "prop_bench_01a", "bench model id");

    const ObjectName bin = names::Resolve(names::Hash("PROP_BIN_01A"));
    Expect(bin.known && bin.title == "Trash Bin", "bin title is Trash Bin, got " + bin.title);

    const ObjectName atm = names::Resolve(names::Hash("prop_atm_02"));
    Expect(atm.known && atm.title == "ATM", "atm title, got " + atm.title);

    const ObjectName soda = names::Resolve(names::Hash("prop_vend_soda_01"));
    Expect(soda.known && soda.title == "Soda Machine", "soda title, got " + soda.title);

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
    Expect(freemode.known && freemode.title == "Online Male", "freemode title, got " + freemode.title);

    const ObjectName michael = names::Resolve(names::Hash("player_zero"));
    Expect(michael.known && michael.title == "Michael", "michael title, got " + michael.title);

    const ObjectName custom = names::Resolve(names::Hash("prop_custom_lamp_01a"));
    Expect(custom.known && custom.title == "Custom Lamp", "custom title, got " + custom.title);

    const ObjectName escape = names::Resolve(names::Hash("prop_fireescape"));
    Expect(escape.known && escape.title == "Fire Escape", "split model id, got " + escape.title);

    const ObjectName turnstyle = names::Resolve(names::Hash("prop_turnstyle_01"));
    Expect(turnstyle.known && turnstyle.title == "Turnstile", "turnstyle title, got " + turnstyle.title);

    const ObjectName elecbox = names::Resolve(names::Hash("prop_elecbox_17_cr"));
    Expect(elecbox.known && elecbox.title == "Electrical Box", "elecbox title, got " + elecbox.title);

    const ObjectName lod = names::Resolve(names::Hash("prop_skip_lod"));
    Expect(lod.skip && !lod.known, "lod models are skipped");

    const ObjectName missing = names::Resolve(names::Hash("not_a_real_prop_zz"));
    Expect(!missing.known && !missing.skip, "unknown hash stays unknown");

    const ObjectName placed = names::Nearby(-301.65726f, -829.5886f, 31.419765f);
    Expect(placed.known && placed.title == "ATM", "placed atm, got " + placed.title);

    const ObjectName nowhere = names::Nearby(0.0f, 0.0f, 5000.0f);
    Expect(!nowhere.known, "empty sky stays unknown");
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
    std::ifstream saved(dir / "ObjectLabel.favorites.csv");
    std::string body((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    Expect(body.find("bench") != std::string::npos && body.find("A1") != std::string::npos &&
               body.find("长凳") != std::string::npos,
           "export file contains the word");
    Expect(fav::Load(Wide(dir)) == 1 && fav::Has("Bench"), "export file loads again");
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
    Expect(settings.maxLabels == 30, "max labels clamps to 30");
    Expect(settings.filter == 0, "bad filter falls back to props");
    Expect(!settings.showModelId && !settings.showDistance && !settings.showUnknown,
           "bool flags parse off");

    config::Get().enabled = true;
    config::Get().distance = 12.5f;
    config::Save();
    config::Load(Wide(dir));
    Expect(config::Get().enabled, "saved enabled flag reloads");
    Expect(config::Get().distance > 12.0f && config::Get().distance < 13.0f, "saved distance reloads");
}

}  // namespace

int main() {
    const auto dir = MakeWorkspace();
    modlog::Open(Wide(dir));
    TestNames(dir);
    TestDict(dir);
    TestFavorites(dir);
    TestGap();
    TestConfig(dir);
    if (g_failed != 0) {
        std::cerr << g_failed << " check(s) failed\n";
        return 1;
    }
    std::cout << "objectlabel tests passed\n";
    return 0;
}
