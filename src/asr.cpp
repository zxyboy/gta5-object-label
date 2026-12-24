#include "asr.hpp"

#include "log.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

namespace asr {
namespace {

constexpr unsigned short kPort = 17831;
constexpr DWORD kProbeMs = 250;
constexpr DWORD kLaunchWaitMs = 90000;
constexpr DWORD kHelloMs = 180000;
constexpr DWORD kReadyMs = 8000;
constexpr DWORD kResultMs = 30000;
constexpr unsigned long long kMaxListenMs = 12000;

std::wstring g_directory;
std::mutex g_launchMu;
std::mutex g_engineMu;
std::string g_workerEngine = "whisper";
std::string g_preference = "auto";
std::string g_deepgramKey;
bool g_winsock = false;

std::wstring TrimWide(std::wstring text) {
    while (!text.empty() && (text.back() == L'\r' || text.back() == L'\n' || text.back() == L' ' ||
                             text.back() == L'\t' || text.back() == L'"'))
        text.pop_back();
    size_t start = 0;
    while (start < text.size() && (text[start] == L' ' || text[start] == L'\t' || text[start] == L'"'))
        ++start;
    return text.substr(start);
}

std::wstring Utf8ToWide(const std::string& text) {
    if (text.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    if (size <= 1) return {};
    std::wstring out(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, out.data(), size);
    out.pop_back();
    return out;
}

bool FileExists(const std::wstring& path) {
    const DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool DirExists(const std::wstring& path) {
    const DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

std::wstring Join(const std::wstring& dir, const wchar_t* name) {
    if (dir.empty()) return name;
    if (dir.back() == L'\\' || dir.back() == L'/') return dir + name;
    return dir + L"\\" + name;
}

bool EnsureWinsock() {
    if (g_winsock) return true;
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    g_winsock = true;
    return true;
}

SOCKET ConnectLocal(DWORD timeoutMs) {
    if (!EnsureWinsock()) return INVALID_SOCKET;
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) return INVALID_SOCKET;
    u_long nonblock = 1;
    ioctlsocket(sock, FIONBIO, &nonblock);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(kPort);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    const int rc = connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    if (rc == 0) {
        nonblock = 0;
        ioctlsocket(sock, FIONBIO, &nonblock);
        return sock;
    }
    if (WSAGetLastError() != WSAEWOULDBLOCK) {
        closesocket(sock);
        return INVALID_SOCKET;
    }
    fd_set writeSet;
    FD_ZERO(&writeSet);
    FD_SET(sock, &writeSet);
    timeval tv{};
    tv.tv_sec = static_cast<long>(timeoutMs / 1000);
    tv.tv_usec = static_cast<long>((timeoutMs % 1000) * 1000);
    if (select(0, nullptr, &writeSet, nullptr, &tv) <= 0) {
        closesocket(sock);
        return INVALID_SOCKET;
    }
    int err = 0;
    int len = sizeof(err);
    getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&err), &len);
    if (err != 0) {
        closesocket(sock);
        return INVALID_SOCKET;
    }
    nonblock = 0;
    ioctlsocket(sock, FIONBIO, &nonblock);
    return sock;
}

bool SendLine(SOCKET sock, const std::string& line) {
    const std::string payload = line + "\n";
    int sent = 0;
    while (sent < static_cast<int>(payload.size())) {
        const int n = send(sock, payload.data() + sent, static_cast<int>(payload.size()) - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

bool RecvLine(SOCKET sock, std::string& line, DWORD timeoutMs) {
    line.clear();
    const DWORD start = GetTickCount();
    while (GetTickCount() - start < timeoutMs) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(sock, &readSet);
        timeval tv{};
        tv.tv_usec = 40 * 1000;
        const int ready = select(0, &readSet, nullptr, nullptr, &tv);
        if (ready < 0) return false;
        if (ready == 0) continue;
        char ch = 0;
        const int n = recv(sock, &ch, 1, 0);
        if (n <= 0) return false;
        if (ch == '\n') return true;
        if (ch != '\r') line.push_back(ch);
        if (line.size() > 4096) return false;
    }
    return false;
}

std::wstring ReadAsrDir() {
    const std::wstring marker = Join(g_directory, L"ObjectLabel.asr.txt");
    std::ifstream in(marker);
    if (in) {
        std::string line;
        std::getline(in, line);
        if (!line.empty() && static_cast<unsigned char>(line[0]) == 0xEF) {
            if (line.size() >= 3) line.erase(0, 3);
        }
        const std::wstring dir = TrimWide(Utf8ToWide(line));
        if (!dir.empty() && FileExists(Join(dir, L"asr_worker.py"))) return dir;
    }
    const std::wstring nested = Join(g_directory, L"asr");
    if (FileExists(Join(nested, L"asr_worker.py"))) return nested;
    if (FileExists(Join(g_directory, L"asr_worker.py"))) return g_directory;
    return {};
}

bool LaunchWorker(const std::wstring& dir) {
    std::wstring python = Join(dir, L".venv\\Scripts\\pythonw.exe");
    if (!FileExists(python)) python = Join(dir, L".venv\\Scripts\\python.exe");
    const std::wstring worker = Join(dir, L"asr_worker.py");
    if (!FileExists(python) || !FileExists(worker)) return false;
    std::wstring cmd = L"\"" + python + L"\" \"" + worker + L"\"";
    std::vector<wchar_t> mutableCmd(cmd.begin(), cmd.end());
    mutableCmd.push_back(L'\0');
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    const DWORD flags = CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP;
    if (!CreateProcessW(python.c_str(), mutableCmd.data(), nullptr, nullptr, FALSE, flags, nullptr,
                        dir.c_str(), &si, &pi)) {
        modlog::Write("asr launch failed");
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    modlog::Write("asr worker started");
    return true;
}

SOCKET ConnectReady(DWORD waitMs) {
    const DWORD start = GetTickCount();
    do {
        SOCKET sock = ConnectLocal(kProbeMs);
        if (sock != INVALID_SOCKET) return sock;
        Sleep(150);
    } while (GetTickCount() - start < waitMs);
    return INVALID_SOCKET;
}

bool ApplyPreference(SOCKET sock) {
    std::string preference;
    {
        std::lock_guard<std::mutex> lock(g_engineMu);
        preference = g_preference.empty() ? "auto" : g_preference;
    }
    std::string key;
    {
        std::lock_guard<std::mutex> lock(g_engineMu);
        key = g_deepgramKey;
    }
    if (!key.empty()) {
        if (!SendLine(sock, "KEY " + key)) return false;
        std::string keyed;
        if (!RecvLine(sock, keyed, 5000)) return false;
    }
    if (!SendLine(sock, "ENGINE " + preference)) return false;
    std::string line;
    if (!RecvLine(sock, line, kHelloMs)) return false;
    if (line.rfind("OK", 0) == 0) return true;
    // Older workers ignore ENGINE and can still answer HELLO.
    if (line.rfind("ERR unknown", 0) == 0) return true;
    modlog::Write("asr engine: " + line);
    return false;
}

bool Hello(SOCKET sock) {
    if (!ApplyPreference(sock)) return false;
    if (!SendLine(sock, "HELLO")) return false;
    const DWORD start = GetTickCount();
    while (GetTickCount() - start < kHelloMs) {
        std::string line;
        if (!RecvLine(sock, line, 1000)) continue;
        if (line.rfind("OK ", 0) == 0) {
            std::lock_guard<std::mutex> lock(g_engineMu);
            if (line.find("parakeet") != std::string::npos) g_workerEngine = "parakeet";
            else if (line.find("sensevoice") != std::string::npos) g_workerEngine = "sensevoice";
            else if (line.find("deepgram") != std::string::npos) g_workerEngine = "deepgram";
            else if (line.find("qwen3") != std::string::npos) g_workerEngine = "qwen3";
            else g_workerEngine = "whisper";
            return true;
        }
        if (line == "LOADING") {
            SendLine(sock, "HELLO");
            continue;
        }
        if (line == "ERR busy") {
            Sleep(120);
            if (!SendLine(sock, "HELLO")) return false;
            continue;
        }
        if (line.rfind("ERR ", 0) == 0) {
            modlog::Write("asr hello: " + line);
            return false;
        }
    }
    return false;
}

SOCKET OpenWorker() {
    SOCKET sock = ConnectLocal(kProbeMs);
    if (sock != INVALID_SOCKET && Hello(sock)) return sock;
    if (sock != INVALID_SOCKET) closesocket(sock);

    std::lock_guard<std::mutex> lock(g_launchMu);
    sock = ConnectLocal(kProbeMs);
    if (sock != INVALID_SOCKET && Hello(sock)) return sock;
    if (sock != INVALID_SOCKET) closesocket(sock);

    const std::wstring dir = ReadAsrDir();
    if (dir.empty() || !DirExists(dir)) return INVALID_SOCKET;
    if (!LaunchWorker(dir)) {
        sock = ConnectReady(2000);
        if (sock != INVALID_SOCKET && Hello(sock)) return sock;
        if (sock != INVALID_SOCKET) closesocket(sock);
        return INVALID_SOCKET;
    }
    sock = ConnectReady(kLaunchWaitMs);
    if (sock == INVALID_SOCKET) return INVALID_SOCKET;
    if (!Hello(sock)) {
        closesocket(sock);
        return INVALID_SOCKET;
    }
    return sock;
}

}  // namespace

void SetDirectory(const std::wstring& directory) { g_directory = directory; }

void SetPreference(const std::string& preference) {
    std::lock_guard<std::mutex> lock(g_engineMu);
    g_preference = preference.empty() ? "auto" : preference;
}

void SetDeepgramKey(const std::string& key) {
    std::lock_guard<std::mutex> lock(g_engineMu);
    g_deepgramKey = key;
}

bool Ensure() {
    SOCKET sock = OpenWorker();
    if (sock == INVALID_SOCKET) return false;
    closesocket(sock);
    return true;
}

std::string WorkerEngine() {
    std::lock_guard<std::mutex> lock(g_engineMu);
    return g_workerEngine;
}

void Warmup() {
    try {
        std::thread([] { Ensure(); }).detach();
    } catch (...) {
    }
}

bool TryListen(Control& control, Result& result) {
    result = {};
    SOCKET sock = OpenWorker();
    if (sock == INVALID_SOCKET) return false;
    modlog::Write("speech: " + WorkerEngine());

    auto fail = [&](const char* error) {
        result = {{}, error};
        SendLine(sock, "CANCEL");
        closesocket(sock);
        return true;
    };

    if (control.cancelled.load()) {
        closesocket(sock);
        return true;
    }
    if (!SendLine(sock, "START")) return fail("语音识别中断");
    std::string line;
    if (!RecvLine(sock, line, kReadyMs)) return fail("语音识别中断");
    if (line.rfind("ERR ", 0) == 0) return fail(line.c_str() + 4);
    if (line != "READY") return fail("英语听写不可用");
    if (control.released.load()) return fail("请等到显示“正在听”再说话");
    control.ready.store(true);

    const unsigned long long deadline = GetTickCount64() + kMaxListenMs;
    while (!control.cancelled.load() && GetTickCount64() < deadline) {
        const auto released = control.released.load();
        // Keep a short tail so the last syllable is not cut off.
        if (released && GetTickCount64() >= released + 450) break;
        Sleep(20);
    }
    if (control.cancelled.load()) {
        SendLine(sock, "CANCEL");
        closesocket(sock);
        return true;
    }
    if (!control.released.load()) {
        SendLine(sock, "STOP");
        RecvLine(sock, line, kResultMs);
        closesocket(sock);
        result = {{}, "没有听清"};
        return true;
    }
    if (!SendLine(sock, "STOP")) return fail("语音识别中断");
    if (!RecvLine(sock, line, kResultMs)) return fail("语音识别中断");
    closesocket(sock);
    if (line.rfind("TEXT ", 0) == 0) {
        result.text = line.substr(5);
        return true;
    }
    if (line.rfind("ERR ", 0) == 0) {
        result.error = line.substr(4);
        return true;
    }
    result.error = "没有听清";
    return true;
}

}  // namespace asr
