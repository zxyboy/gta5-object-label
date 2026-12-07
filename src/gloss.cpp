#define COBJMACROS
#define INITGUID

#include "gloss.hpp"

#include "dict.hpp"
#include "fav.hpp"

#include <windows.h>
#include <sapi.h>

#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace gloss {
namespace {

constexpr UINT kShow = WM_APP + 1;
constexpr UINT kHide = WM_APP + 2;

std::mutex g_mu;
std::wstring g_text;
std::wstring g_speak;
std::string g_title;
std::vector<Gloss> g_shown;
bool g_visible = false;
ULONGLONG g_hideAt = 0;
HWND g_hwnd = nullptr;
HANDLE g_ready = nullptr;
ISpVoice* g_voice = nullptr;

std::wstring Widen(const std::string& text) {
    if (text.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    if (size <= 1) return {};
    std::wstring out(static_cast<size_t>(size - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, out.data(), size);
    return out;
}

std::vector<std::string> Words(const std::string& title) {
    std::vector<std::string> words;
    std::string word;
    auto flush = [&]() {
        if (!word.empty()) words.push_back(word);
        word.clear();
    };
    for (unsigned char c : title) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '\'') word.push_back(static_cast<char>(c));
        else flush();
    }
    flush();
    return words;
}

std::string Card(const std::string& title) {
    std::string out = title;
    out += "\n";
    g_shown.clear();
    const auto words = Words(title);
    if (words.empty()) {
        out += "\nNo word to look up.";
        return out;
    }
    bool saved = true;
    for (const std::string& word : words) {
        Gloss gloss = dict::Lookup(word);
        g_shown.push_back(gloss);
        if (!fav::Has(gloss.word)) saved = false;
        out += "\n";
        out += word;
        out += "\n";
        if (!gloss.found) {
            if (!gloss.level.empty()) {
                out += gloss.level;
                out += "\n";
            }
            out += "not in the offline dictionary\n";
            continue;
        }
        if (!gloss.level.empty()) {
            out += gloss.level;
            out += "  ";
        }
        if (!gloss.pos.empty()) {
            out += gloss.pos;
            out += ".  ";
        }
        if (!gloss.chinese.empty()) out += gloss.chinese;
        out += "\n";
        if (!gloss.phonetic.empty()) {
            out += gloss.phonetic;
            out += "\n";
        }
    }
    if (saved) {
        out += "\n已收藏 ";
        out += std::to_string(fav::Count());
        out += " 个词\n已写入 ObjectLabel.favorites.csv\n";
    } else {
        out += "\nF6 或方向键右收藏\nF5 或方向键左关闭\n";
    }
    return out;
}

void Publish(const std::string& title, bool speak) {
    const std::wstring card = Widen(Card(title));
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_title = title;
        g_text = card;
        g_speak = speak ? Widen(title) : std::wstring();
        g_visible = true;
        if (speak) g_hideAt = GetTickCount64() + 30000;
    }
    if (g_hwnd) PostMessageW(g_hwnd, kShow, 0, 0);
}

void Speak(const std::wstring& title) {
    if (!g_voice || title.empty()) return;
    std::wstring xml = L"<lang langid=\"409\">";
    for (wchar_t c : title) {
        if (c == L'<' || c == L'>' || c == L'&') continue;
        xml.push_back(c);
    }
    xml += L"</lang>";
    g_voice->Speak(xml.c_str(), static_cast<DWORD>(SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_XML), nullptr);
}

void Place(HWND hwnd, const std::wstring& text) {
    int lines = 1;
    for (wchar_t c : text) {
        if (c == L'\n') ++lines;
    }
    if (lines > 24) lines = 24;
    const int width = 460;
    const int height = 28 + lines * 24;
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    SetWindowPos(hwnd, HWND_TOPMOST, work.right - width - 28, work.top + 72, width, height,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void Paint(HWND hwnd) {
    std::wstring text;
    std::wstring speak;
    bool visible = false;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        text = g_text;
        speak = g_speak;
        visible = g_visible;
        g_speak.clear();
    }
    PAINTSTRUCT paint{};
    HDC dc = BeginPaint(hwnd, &paint);
    if (!visible || text.empty()) {
        EndPaint(hwnd, &paint);
        return;
    }
    RECT client{};
    GetClientRect(hwnd, &client);
    RECT rect = client;
    HBRUSH bg = CreateSolidBrush(RGB(18, 22, 28));
    FillRect(dc, &rect, bg);
    DeleteObject(bg);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 214, 96));
    HFONT font = CreateFontW(-20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
    HGDIOBJ old = SelectObject(dc, font);
    RECT textRect{16, 12, client.right - 16, client.bottom - 12};
    DrawTextW(dc, text.c_str(), -1, &textRect, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    DeleteObject(font);
    EndPaint(hwnd, &paint);
    Speak(speak);
}

LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    (void)wparam;
    (void)lparam;
    if (msg == WM_PAINT) {
        Paint(hwnd);
        return 0;
    }
    if (msg == kShow) {
        std::wstring text;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            text = g_text;
        }
        Place(hwnd, text);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    if (msg == kHide) {
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    if (msg == WM_TIMER) {
        HWND game = FindWindowW(L"grcWindow", nullptr);
        if (game) SetWindowLongPtrW(hwnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(game));
        bool visible = false;
        bool expired = false;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            if (g_visible && g_hideAt != 0 && GetTickCount64() >= g_hideAt) {
                g_visible = false;
                g_speak.clear();
                g_hideAt = 0;
                expired = true;
            }
            visible = g_visible;
        }
        if (expired) {
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        if (visible) {
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        }
        return 0;
    }
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void UiMain() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, reinterpret_cast<void**>(&g_voice));
    if (g_voice) g_voice->SetRate(-1);

    WNDCLASSW wc{};
    wc.lpfnWndProc = Proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = CreateSolidBrush(RGB(18, 22, 28));
    wc.lpszClassName = L"ObjectLabelGloss";
    RegisterClassW(&wc);
    HWND game = FindWindowW(L"grcWindow", nullptr);
    g_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, wc.lpszClassName,
                              L"ObjectLabel", WS_POPUP, 0, 0, 460, 180, game, nullptr, wc.hInstance,
                              nullptr);
    if (g_hwnd) SetTimer(g_hwnd, 1, 300, nullptr);
    SetEvent(g_ready);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

void Ensure() {
    if (g_ready) return;
    g_ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::thread(UiMain).detach();
    WaitForSingleObject(g_ready, 3000);
}

}  // namespace

void Show(const std::string& title) {
    Ensure();
    Publish(title, true);
}

void ResetTimer() {
    std::lock_guard<std::mutex> lock(g_mu);
    if (g_visible) g_hideAt = GetTickCount64() + 30000;
}

int Favorite() {
    if (!g_visible || g_shown.empty()) return -1;
    const std::vector<Gloss> shown = g_shown;
    const std::string title = g_title;
    int added = 0;
    bool failed = false;
    for (const Gloss& gloss : shown) {
        ::Favorite item;
        item.word = gloss.word;
        item.level = gloss.level;
        item.pos = gloss.pos;
        item.phonetic = gloss.phonetic;
        item.chinese = gloss.chinese;
        item.object = title;
        const int result = fav::Add(item);
        if (result < 0) failed = true;
        else added += result;
    }
    Publish(title, false);
    if (added == 0 && failed) return -1;
    return added;
}

void Hide() {
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_visible = false;
        g_speak.clear();
        g_hideAt = 0;
    }
    if (g_hwnd) PostMessageW(g_hwnd, kHide, 0, 0);
}

bool Visible() {
    std::lock_guard<std::mutex> lock(g_mu);
    return g_visible;
}

std::string Title() {
    std::lock_guard<std::mutex> lock(g_mu);
    return g_title;
}

}  // namespace gloss
