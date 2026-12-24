#include "reload.hpp"

#include "config.hpp"
#include "dict.hpp"
#include "fav.hpp"
#include "highlight.hpp"
#include "ignore.hpp"
#include "listen.hpp"
#include "practice.hpp"
#include "log.hpp"
#include "names.hpp"

#include <windows.h>

#include <atomic>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <system_error>

namespace reload {
namespace {

using Stamp = std::filesystem::file_time_type;

std::wstring g_dir;
std::atomic<bool> g_requested{false};
Stamp g_levelsLoaded{};
Stamp g_dictLoaded{};
Stamp g_itemsLoaded{};

struct Job {
    std::wstring dir;
    bool rebuildDict = false;
    std::shared_ptr<const dict::Table> words;
};

struct Result {
    std::shared_ptr<const dict::Table> words;
    std::shared_ptr<const names::Table> names;
    bool dictChanged = false;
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

void Say(const std::string& text) {
    g_notice = text;
    g_noticeUntil = GetTickCount64() + 4000;
}

DWORD WINAPI Worker(LPVOID param) {
    std::unique_ptr<Job> job(static_cast<Job*>(param));
    auto result = std::make_unique<Result>();
    result->dictChanged = job->rebuildDict;
    result->words = job->rebuildDict ? dict::Build(job->dir) : job->words;
    result->names = names::Build(job->dir, result->words);
    std::lock_guard<std::mutex> lock(g_mu);
    g_ready = std::move(result);
    g_busy = false;
    return 0;
}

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
    const int words = dict::Size(*dict::Current());
    names::Install(result->names);
    result.reset();
    ReleaseLater(std::move(old));
    modlog::Write("reloaded, " + std::to_string(count) + " english names, " + std::to_string(words) +
                  " dictionary entries");
    Say("Reloaded  " + std::to_string(count) + " names  " + std::to_string(words) + " words");
}

void StartReload() {
    {
        std::lock_guard<std::mutex> lock(g_mu);
        if (g_busy || g_ready) return;
    }
    config::Load(g_dir);
    speech::Reload();
    if (fav::Load(g_dir) < 0) {
        practice::Stop();
        Say("Cannot read favorites. Check the CSV and press F11.");
        return;
    }
    ignore::Load(g_dir);
    highlight::Load(g_dir);
    if (!practice::Reload()) {
        Say("Cannot reload review progress. Check the CSV and press F11.");
        return;
    }

    const Stamp levels = StampOf(L"ObjectLabel.levels.txt");
    const Stamp words = StampOf(L"ObjectLabel.dict.txt");
    const Stamp items = StampOf(L"ObjectLabel.items.txt");
    auto job = std::make_unique<Job>();
    job->dir = g_dir;
    // The dictionary is the slow part, so it is only reread when one of its files changed.
    job->rebuildDict = levels != g_levelsLoaded || words != g_dictLoaded || items != g_itemsLoaded;
    job->words = dict::Current();
    g_levelsLoaded = levels;
    g_dictLoaded = words;
    g_itemsLoaded = items;
    modlog::Write(job->rebuildDict ? "reloading models and dictionary" : "reloading models");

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
        Say("Reload failed");
        return;
    }
    CloseHandle(thread);
    Say("Reloading...");
}

}  // namespace

void Start(const std::wstring& directory) {
    g_dir = directory;
    g_levelsLoaded = StampOf(L"ObjectLabel.levels.txt");
    g_dictLoaded = StampOf(L"ObjectLabel.dict.txt");
    g_itemsLoaded = StampOf(L"ObjectLabel.items.txt");
}

void Request() { g_requested.store(true); }

void Poll() {
    InstallReady();
    if (g_requested.exchange(false) && !g_dir.empty()) StartReload();
}

std::string Notice() {
    if (g_notice.empty() || GetTickCount64() >= g_noticeUntil) return {};
    return g_notice;
}

}  // namespace reload
