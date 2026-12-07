#include "reload.hpp"

#include "config.hpp"
#include "dict.hpp"
#include "fav.hpp"
#include "log.hpp"
#include "names.hpp"

#include <windows.h>

#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <system_error>

namespace reload {
namespace {

using Stamp = std::filesystem::file_time_type;

struct Watch {
    const wchar_t* file;
    Stamp loaded{};
    Stamp seen{};
};

enum : int { kIni, kFavorites, kLevels, kDict, kModels, kCount };

Watch g_watch[kCount] = {
    {L"ObjectLabel.ini"},
    {L"ObjectLabel.favorites.csv"},
    {L"ObjectLabel.levels.txt"},
    {L"ObjectLabel.dict.txt"},
    {L"ObjectLabel.models.txt"},
};

std::wstring g_dir;
ULONGLONG g_nextCheck = 0;

struct Job {
    std::wstring dir;
    bool rebuildDict = false;
    std::shared_ptr<const dict::Table> words;
    std::string what;
};

struct Result {
    std::shared_ptr<const dict::Table> words;
    std::shared_ptr<const names::Table> names;
    bool dictChanged = false;
    std::string what;
};

std::mutex g_mu;
bool g_busy = false;
std::unique_ptr<Result> g_ready;

std::string g_notice;
ULONGLONG g_noticeUntil = 0;

Stamp StampOf(const wchar_t* file) {
    std::error_code ec;
    const Stamp stamp = std::filesystem::last_write_time(std::filesystem::path(g_dir) / file, ec);
    return ec ? Stamp{} : stamp;
}

std::string Narrow(const wchar_t* text) {
    std::string out;
    for (; *text; ++text) out.push_back(static_cast<char>(*text));
    return out;
}

DWORD WINAPI Worker(LPVOID param) {
    std::unique_ptr<Job> job(static_cast<Job*>(param));
    auto result = std::make_unique<Result>();
    result->what = job->what;
    result->dictChanged = job->rebuildDict;
    result->words = job->rebuildDict ? dict::Build(job->dir) : job->words;
    result->names = names::Build(job->dir, result->words);
    std::lock_guard<std::mutex> lock(g_mu);
    g_ready = std::move(result);
    g_busy = false;
    return 0;
}

// A file counts as changed once its time differs from the loaded one and has held
// still for one check, so a save that is still being written is not read half-done.
bool Settled(Watch& watch) {
    const Stamp now = StampOf(watch.file);
    if (now == watch.loaded) {
        watch.seen = now;
        return false;
    }
    if (now != watch.seen) {
        watch.seen = now;
        return false;
    }
    return true;
}

void Accept(Watch& watch) { watch.loaded = watch.seen; }

struct Old {
    std::shared_ptr<const dict::Table> words;
    std::shared_ptr<const names::Table> names;
};

DWORD WINAPI Release(LPVOID param) {
    delete static_cast<Old*>(param);
    return 0;
}

// Freeing a full dictionary takes long enough to drop a frame, so the old tables
// are released on a short-lived thread instead of the script thread.
void ReleaseLater(std::unique_ptr<Old> old) {
    Old* raw = old.release();
    HANDLE thread = CreateThread(nullptr, 0, &Release, raw, 0, nullptr);
    if (thread) CloseHandle(thread);
    else delete raw;
}

void InstallReady() {
    std::unique_ptr<Result> result;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        result = std::move(g_ready);
    }
    if (!result) return;
    auto old = std::make_unique<Old>();
    old->names = names::Current();
    if (result->dictChanged) {
        old->words = dict::Current();
        dict::Install(result->words);
    }
    const int count = names::Size(*result->names);
    names::Install(result->names);
    const std::string what = result->what;
    result.reset();
    ReleaseLater(std::move(old));
    modlog::Write("reloaded " + what + ", " + std::to_string(count) + " english names");
    g_notice = "Reloaded " + what;
    g_noticeUntil = GetTickCount64() + 4000;
}

}  // namespace

void Start(const std::wstring& directory) {
    g_dir = directory;
    for (Watch& watch : g_watch) {
        watch.loaded = StampOf(watch.file);
        watch.seen = watch.loaded;
    }
    g_nextCheck = GetTickCount64() + 1000;
}

void Poll() {
    InstallReady();
    const ULONGLONG now = GetTickCount64();
    if (g_dir.empty() || now < g_nextCheck) return;
    g_nextCheck = now + 1000;

    if (Settled(g_watch[kIni])) {
        Accept(g_watch[kIni]);
        config::Load(g_dir);
        modlog::Write("reloaded ObjectLabel.ini");
    }
    if (Settled(g_watch[kFavorites])) {
        Accept(g_watch[kFavorites]);
        fav::Load(g_dir);
    }

    {
        std::lock_guard<std::mutex> lock(g_mu);
        if (g_busy || g_ready) return;
    }
    const bool levels = Settled(g_watch[kLevels]);
    const bool words = Settled(g_watch[kDict]);
    const bool models = Settled(g_watch[kModels]);
    if (!levels && !words && !models) return;

    auto job = std::make_unique<Job>();
    job->dir = g_dir;
    job->rebuildDict = levels || words;
    job->words = dict::Current();
    for (int i : {kLevels, kDict, kModels}) {
        const bool changed = (i == kLevels && levels) || (i == kDict && words) || (i == kModels && models);
        if (!changed) continue;
        Accept(g_watch[i]);
        if (!job->what.empty()) job->what += ", ";
        job->what += Narrow(g_watch[i].file);
    }
    modlog::Write("reloading " + job->what);
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_busy = true;
    }
    Job* raw = job.release();
    HANDLE thread = CreateThread(nullptr, 0, &Worker, raw, 0, nullptr);
    if (!thread) {
        delete raw;
        std::lock_guard<std::mutex> lock(g_mu);
        g_busy = false;
        modlog::Write("reload thread failed");
        return;
    }
    CloseHandle(thread);
}

std::string Notice() {
    if (g_notice.empty() || GetTickCount64() >= g_noticeUntil) return {};
    return g_notice;
}

}  // namespace reload
