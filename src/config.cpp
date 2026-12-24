#include "config.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace config {
namespace {

Settings g_settings;
std::wstring g_directory;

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

bool ParseBool(const std::string& value, bool fallback) {
    const std::string v = Lower(Trim(value));
    if (v == "1" || v == "true" || v == "yes" || v == "on") return true;
    if (v == "0" || v == "false" || v == "no" || v == "off") return false;
    return fallback;
}

std::string FormatFloat(float value) {
    char buf[32];
    const auto result = std::to_chars(buf, buf + sizeof(buf), value, std::chars_format::general, 6);
    if (result.ec != std::errc()) return "0";
    return std::string(buf, result.ptr);
}

void Clamp(Settings& settings) {
    if (settings.maxDistance < 0.0f) settings.maxDistance = 0.0f;
    if (settings.maxLabelsLimit < 0) settings.maxLabelsLimit = 0;
    if (settings.distance < 1.0f) settings.distance = 1.0f;
    if (settings.maxLabels < 1) settings.maxLabels = 1;
    if (settings.maxDistance >= 1.0f && settings.distance > settings.maxDistance) {
        settings.distance = settings.maxDistance;
    }
    if (settings.maxLabelsLimit >= 1 && settings.maxLabels > settings.maxLabelsLimit) {
        settings.maxLabels = settings.maxLabelsLimit;
    }
    if (settings.placeDistance < 10.0f) settings.placeDistance = 10.0f;
    if (settings.placeDistance > 150.0f) settings.placeDistance = 150.0f;
    if (settings.maxPlaces < 1) settings.maxPlaces = 1;
    if (settings.maxPlaces > 12) settings.maxPlaces = 12;
    if (settings.filter < 0 || settings.filter > 4) settings.filter = 0;
    if (settings.wordSeconds < 0) settings.wordSeconds = 0;
    auto clampByte = [](int value) { return value < 0 ? 0 : value > 255 ? 255 : value; };
    settings.highlightR = clampByte(settings.highlightR);
    settings.highlightG = clampByte(settings.highlightG);
    settings.highlightB = clampByte(settings.highlightB);
}

void Apply(Settings& settings, const std::string& key, const std::string& value) {
    if (key == "enabled") settings.enabled = ParseBool(value, settings.enabled);
    else if (key == "distance") settings.distance = std::strtof(value.c_str(), nullptr);
    else if (key == "max_distance") settings.maxDistance = std::strtof(value.c_str(), nullptr);
    else if (key == "max_labels") settings.maxLabels = std::atoi(value.c_str());
    else if (key == "max_labels_limit") settings.maxLabelsLimit = std::atoi(value.c_str());
    else if (key == "place_distance") settings.placeDistance = std::strtof(value.c_str(), nullptr);
    else if (key == "max_places") settings.maxPlaces = std::atoi(value.c_str());
    else if (key == "filter") settings.filter = std::atoi(value.c_str());
    else if (key == "show_model_id") settings.showModelId = ParseBool(value, settings.showModelId);
    else if (key == "show_distance") settings.showDistance = ParseBool(value, settings.showDistance);
    else if (key == "show_unknown") settings.showUnknown = ParseBool(value, settings.showUnknown);
    else if (key == "line_of_sight") settings.lineOfSight = ParseBool(value, settings.lineOfSight);
    else if (key == "map_blips") settings.mapBlips = ParseBool(value, settings.mapBlips);
    else if (key == "show_help") settings.showHelp = ParseBool(value, settings.showHelp);
    else if (key == "word_seconds") settings.wordSeconds = std::atoi(value.c_str());
    else if (key == "ignore_show_box") settings.ignoreShowBox = ParseBool(value, settings.ignoreShowBox);
    else if (key == "highlight_color") {
        int r = settings.highlightR;
        int g = settings.highlightG;
        int b = settings.highlightB;
        if (std::sscanf(value.c_str(), "%d,%d,%d", &r, &g, &b) == 3) {
            settings.highlightR = r;
            settings.highlightG = g;
            settings.highlightB = b;
        }
    } else if (key == "asr") settings.asr = Lower(Trim(value));
}

void NormalizeAsr(Settings& settings) {
    if (settings.asr == "sense-voice" || settings.asr == "sensevoicesmall" ||
        settings.asr == "sensevoice-small")
        settings.asr = "sensevoice";
    if (settings.asr == "nova-3" || settings.asr == "nova3" || settings.asr == "deepgram-nova-3")
        settings.asr = "deepgram";
    if (settings.asr == "qwen" || settings.asr == "qwen3-asr" || settings.asr == "qwen3asr")
        settings.asr = "qwen3";
    if (settings.asr == "parakeet" || settings.asr == "sensevoice" || settings.asr == "qwen3" ||
        settings.asr == "whisper" || settings.asr == "deepgram" || settings.asr == "windows" ||
        settings.asr == "sapi") {
        if (settings.asr == "sapi") settings.asr = "windows";
        return;
    }
    settings.asr = "auto";
}

}  // namespace

Settings& Get() { return g_settings; }

const std::wstring& Directory() { return g_directory; }

void Load(const std::wstring& directory) {
    g_directory = directory;
    g_settings = Settings{};
    std::filesystem::path path(directory);
    path /= L"ObjectLabel.ini";
    std::ifstream in(path);
    if (!in) {
        Save();
        return;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && static_cast<unsigned char>(line[0]) == 0xEF) continue;
        const auto comment = line.find('#');
        if (comment != std::string::npos) line.resize(comment);
        line = Trim(line);
        if (line.empty() || line[0] == '[' || line[0] == ';') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        Apply(g_settings, Lower(Trim(line.substr(0, eq))), Trim(line.substr(eq + 1)));
    }
    Clamp(g_settings);
    NormalizeAsr(g_settings);
}

void Save() {
    if (g_directory.empty()) return;
    Clamp(g_settings);
    NormalizeAsr(g_settings);
    std::filesystem::path path(g_directory);
    path /= L"ObjectLabel.ini";
    const std::filesystem::path temp(path.wstring() + L".tmp");
    std::ofstream out(temp, std::ios::out | std::ios::trunc);
    if (!out) return;
    out << "# ObjectLabel\n";
    out << "# 一行一个设置。# 后面是注释，程序不读取。改完后在游戏里按 F11 重新读取。\n";
    out << "# F1 留给游戏录像，F4 留给 Native Trainer。\n";
    out << "#\n";
    out << "# F7  显示或隐藏名字\n";
    out << "# F8  物体 / 物体+载具 / 全部 / 仅载具 / 仅道具\n";
    out << "# F9  显示或隐藏模型名\n";
    out << "# F10 显示或隐藏不认识的物体\n";
    out << "# F2  只显示看得见的，或穿墙显示\n";
    out << "# F3  暂停地图上的自定义图标。左下角小地图不显示\n";
    out << "# F11 重新读取名字、词典、忽略单词、收藏、复习进度和这份配置\n";
    out << "# Insert  在状态栏左侧展开或收起按键帮助。状态栏固定在单词卡上方\n";
    out << "# F12  把当前驾驶的车、飞机或船存成这个主角的默认载具\n";
    out << "# Page Up 叫车    Page Down 叫飞机    Home 叫船\n";
    out << "# - 和 = 改距离，每次 5 米，小键盘加减也可以    [ 和 ] 改同时显示的数量，每次 5 个\n";
    out << "# E / Back / 方向键右 查黄字对准的单词    F5 / 方向键左关掉单词卡    F6 收藏或取消收藏    Delete 或手柄方向键下忽略或恢复\n";
    out << "# 方向键右：窗口关上时查词，窗口开着且仍是当前名字时收藏或取消收藏\n";
    out << "# 查词窗口开着时，H 或手柄方向键上把当前整句加入或移出重点显示名单\n";
    out << "# End：联想    \\ / Back+右：到期复习    ; / Back+下：找物品\n";
    out << "# 练习中 E / Back 确认或下一题。题目未揭晓或找物品时，方向键右也等于 E。F5 / 左退出。按住空格 / RB 说话。\n";
    out << "# 查词窗口开着时，按住空格或 RB 说出当前单词，松开后显示发音正确或发音错误。\n";
    out << "# 语音优先使用本机 Parakeet，其次 faster-whisper。asr\\setup.bat 会写出 ObjectLabel.asr.txt。找不到该进程时退回 Windows 英语听写。\n";
    out << "# F6 / 右判对，Delete / 下判错（找物品时跳过，不扣分）。\n";
    out << "# ObjectLabel.ignore.txt：一行一个单词或名字。ignore_show_box=0 时这些词不画在画面上，默认 1 只留框和距离。对准后仍可按 E 查词\n";
    out << "# ObjectLabel.highlight.txt：一行一个完整名字。这些名字用 highlight_color 重点显示\n";
    out << "#\n";
    out << "# ObjectLabel.hash.txt：一行一个，0x哈希 = 英文名，用在 Unknown object 之前\n";
    out << "# ObjectLabel.places.txt：一行一个，x, y, z = 英文名，补目录里没有的建筑\n";
    out << "# ObjectLabel.models.txt：一行一个，模型名 = 英文名，盖过内置名字\n";
    out << "\n";
    out << "# 1 显示名字，0 关闭。F7 也会改这一项。\n";
    out << "enabled=" << (g_settings.enabled ? 1 : 0) << "\n";
    out << "\n";
    out << "# 当前感应距离，单位是米。量的是人物到物体表面的空隙。\n";
    out << "distance=" << FormatFloat(g_settings.distance) << "\n";
    out << "\n";
    out << "# 距离上限。0 表示不封顶。键盘加减和上面的 distance 都不能超过这个数。\n";
    out << "max_distance=" << FormatFloat(g_settings.maxDistance) << "\n";
    out << "\n";
    out << "# 同时显示多少个名字。物体、载具、武器共用这一个数量。\n";
    out << "max_labels=" << g_settings.maxLabels << "\n";
    out << "\n";
    out << "# 数量上限。0 表示不封顶。键盘加减和上面的 max_labels 都不能超过这个数。\n";
    out << "max_labels_limit=" << g_settings.maxLabelsLimit << "\n";
    out << "\n";
    out << "# 商店、工厂、建筑名的显示距离，单位是米。和上面的物体距离分开，范围 10 到 150。\n";
    out << "place_distance=" << FormatFloat(g_settings.placeDistance) << "\n";
    out << "\n";
    out << "# 同时显示多少个地点名。范围 1 到 12。\n";
    out << "max_places=" << g_settings.maxPlaces << "\n";
    out << "\n";
    out << "# 0 只标物体，1 物体和载具，2 全部，3 只标载具，4 只标可捡起的道具。F8 按这个顺序切换。\n";
    out << "filter=" << g_settings.filter << "\n";
    out << "\n";
    out << "# 1 在英文名下面再显示模型名，例如 prop_bench_01a。默认关闭。F9 切换。\n";
    out << "show_model_id=" << (g_settings.showModelId ? 1 : 0) << "\n";
    out << "\n";
    out << "# 1 在英文名下面显示距离。\n";
    out << "show_distance=" << (g_settings.showDistance ? 1 : 0) << "\n";
    out << "\n";
    out << "# 1 连还不认识的物体也显示。0 只显示已经有英文名的。F10 切换。\n";
    out << "show_unknown=" << (g_settings.showUnknown ? 1 : 0) << "\n";
    out << "\n";
    out << "# 1 只显示镜头看得到的。0 墙后面的也显示。玻璃不算挡住。F2 切换。\n";
    out << "line_of_sight=" << (g_settings.lineOfSight ? 1 : 0) << "\n";
    out << "\n";
    out << "# 1 在暂停地图（Esc）上显示医院、警局等自定义图标。默认关闭，小地图不显示。F3 切换。\n";
    out << "map_blips=" << (g_settings.mapBlips ? 1 : 0) << "\n";
    out << "\n";
    out << "# 1 显示按键帮助。0 只显示当前状态。默认关闭。Insert 切换。\n";
    out << "show_help=" << (g_settings.showHelp ? 1 : 0) << "\n";
    out << "\n";
    out << "# 单词详情停留的秒数。默认 30。0 表示一直显示，直到按 F5 关掉。\n";
    out << "word_seconds=" << g_settings.wordSeconds << "\n";
    out << "\n";
    out << "# 忽略的名字：0 完全不画。1 仍画框和距离，不写单词。默认 1。\n";
    out << "ignore_show_box=" << (g_settings.ignoreShowBox ? 1 : 0) << "\n";
    out << "\n";
    out << "# 重点显示颜色，格式 R,G,B，每项 0 到 255。默认 80,220,255。\n";
    out << "highlight_color=" << g_settings.highlightR << "," << g_settings.highlightG << "," << g_settings.highlightB
        << "\n";
    out << "\n";
    out << "# 语音识别：auto 先 Parakeet，再 SenseVoice，再 whisper，再 Windows。也可写成 parakeet、sensevoice、qwen3、whisper、deepgram 或 windows。改完按 F11。\n";
    out << "# deepgram 使用 Nova-3，API key 写在 ObjectLabel.deepgram.txt，不要写进这份配置。\n";
    out << "asr=" << g_settings.asr << "\n";
    out.flush();
    if (!out) return;
    out.close();
    std::error_code error;
    std::filesystem::copy_file(temp, path, std::filesystem::copy_options::overwrite_existing, error);
    std::filesystem::remove(temp, error);
}

}  // namespace config
