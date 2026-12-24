#define COBJMACROS
#define INITGUID

#include "gloss.hpp"

#include "config.hpp"
#include "dict.hpp"
#include "fav.hpp"
#include "highlight.hpp"
#include "ignore.hpp"
#include "listen.hpp"
#include "review.hpp"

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
constexpr UINT kCue = WM_APP + 3;

std::mutex g_mu;
std::wstring g_text;
std::wstring g_speak;
std::wstring g_cue;
std::string g_title;
std::vector<Gloss> g_shown;
bool g_visible = false;
bool g_hold = false;
ULONGLONG g_hideAt = 0;
HWND g_hwnd = nullptr;
HANDLE g_ready = nullptr;
ISpVoice* g_voice = nullptr;
RECT g_card{};
RECT g_game{};
bool g_hasPlace = false;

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

std::string Phrase(const std::vector<std::string>& words) {
    std::string phrase;
    for (const std::string& word : words) {
        if (!phrase.empty()) phrase += " ";
        phrase += word;
    }
    return phrase;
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
    const std::string phrase = Phrase(words);
    const bool saved = fav::Has(phrase);
    auto append = [&](const std::string& label, const Gloss& gloss) {
        g_shown.push_back(gloss);
        out += "\n";
        out += label;
        out += "\n";
        if (!gloss.found) {
            if (!gloss.level.empty()) {
                out += gloss.level;
                out += "\n";
            }
            out += "not in the offline dictionary\n";
            return;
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
    };
    const Gloss item = dict::LookupItem(title);
    if (item.found) append(title, item);
    for (const std::string& word : words) append(word, dict::Lookup(word));
    out += "\n";
    if (ignore::Hides(title)) {
        out += "已忽略，名字不再显示\nDelete 或方向键下从忽略名单移除\n";
    } else {
        out += "Delete 或方向键下忽略这句，不再显示\n";
    }
    if (saved) {
        out += "已收藏 ";
        out += std::to_string(fav::Count());
        out += " 条\nF6 或方向键右取消收藏\n";
    } else {
        out += "F6 或方向键右收藏整句\n";
    }
    if (highlight::Has(title)) {
        out += "已重点显示\nH 或方向键上从重点名单移除\n";
    } else {
        out += "H 或方向键上加入重点显示\n";
    }
    out += "F5 或方向键左关闭\n";
    out += "按住空格或 RB 检查发音  ";
    out += speech::Engine();
    out += "\n";
    return out;
}

ULONGLONG WordHideAt() {
    const int seconds = config::Get().wordSeconds;
    if (seconds <= 0) return 0;
    return GetTickCount64() + static_cast<ULONGLONG>(seconds) * 1000ULL;
}

void Publish(const std::string& title, bool speak) {
    const std::wstring card = Widen(Card(title));
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_title = title;
        g_text = card;
        g_speak = speak ? Widen(title) : std::wstring();
        g_visible = true;
        if (speak) g_hideAt = WordHideAt();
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
    if (lines > 22) lines = 22;
    RECT game{};
    HWND owner = FindWindowW(L"grcWindow", nullptr);
    if (owner) {
        RECT client{};
        if (GetClientRect(owner, &client)) {
            POINT origin{0, 0};
            ClientToScreen(owner, &origin);
            game.left = origin.x;
            game.top = origin.y;
            game.right = origin.x + client.right;
            game.bottom = origin.y + client.bottom;
        }
    }
    if (game.right <= game.left || game.bottom <= game.top) {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &game, 0);
    }
    const int gameW = game.right - game.left;
    const int gameH = game.bottom - game.top;
    if (gameW < 1 || gameH < 1) return;
    // Cash and wanted stars occupy about the top 12% once the safe zone is applied.
    // A fixed pixel inset pushes this card down over the right-side prompts on a
    // short window, the same way a low top-left bar covers the help text.
    const int topInset = gameH * 14 / 100;
    const int bottomInset = gameH * 18 / 100;
    int topSafe = game.top + topInset;
    int bottomLimit = game.bottom - bottomInset;
    if (bottomLimit - topSafe < 120) {
        topSafe = game.top + 16;
        bottomLimit = game.bottom - 16;
    }
    int width = 540;
    const int maxWidth = gameW * 36 / 100;
    if (maxWidth > 320 && width > maxWidth) width = maxWidth;
    int height = 40 + lines * 36;
    const int room = bottomLimit - topSafe;
    if (room > 96 && height > room) height = room;
    const int x = game.right - width - 18;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_game = game;
        g_card.left = x;
        g_card.top = topSafe;
        g_card.right = x + width;
        g_card.bottom = topSafe + height;
        g_hasPlace = true;
    }
    SetWindowPos(hwnd, HWND_TOPMOST, x, topSafe, width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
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
    const Settings& paintCfg = config::Get();
    const COLORREF normal = RGB(255, 214, 96);
    const COLORREF marked = RGB(paintCfg.highlightR, paintCfg.highlightG, paintCfg.highlightB);
    bool titleLine = true;
    SetTextColor(dc, normal);
    HFONT font = CreateFontW(-28, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
    HGDIOBJ old = SelectObject(dc, font);
    const int left = 22;
    const int right = client.right - 22;
    int y = 18;
    size_t start = 0;
    while (start <= text.size() && y < client.bottom - 18) {
        size_t end = text.find(L'\n', start);
        if (end == std::wstring::npos) end = text.size();
        std::wstring line = text.substr(start, end - start);
        SetTextColor(dc, titleLine && highlight::Has(Title()) ? marked : normal);
        titleLine = false;
        const bool ok = !line.empty() && line[0] == L'✓';
        const bool bad = !line.empty() && line[0] == L'✗';
        int textLeft = left;
        if (ok || bad) {
            HPEN pen = CreatePen(PS_SOLID, 3, ok ? RGB(72, 199, 116) : RGB(232, 84, 84));
            HGDIOBJ oldPen = SelectObject(dc, pen);
            if (ok) {
                MoveToEx(dc, left, y + 16, nullptr);
                LineTo(dc, left + 8, y + 24);
                LineTo(dc, left + 22, y + 6);
            } else {
                MoveToEx(dc, left + 2, y + 7, nullptr);
                LineTo(dc, left + 20, y + 25);
                MoveToEx(dc, left + 20, y + 7, nullptr);
                LineTo(dc, left + 2, y + 25);
            }
            SelectObject(dc, oldPen);
            DeleteObject(pen);
            textLeft = left + 30;
            line.erase(0, 1);
            if (!line.empty() && line[0] == L' ') line.erase(0, 1);
        }
        RECT lineRect{textLeft, y, right, client.bottom - 18};
        if (line.empty()) {
            y += 36;
        } else {
            DrawTextW(dc, line.c_str(), -1, &lineRect, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
            const int height = lineRect.bottom - lineRect.top;
            lineRect.bottom = lineRect.top + height;
            DrawTextW(dc, line.c_str(), -1, &lineRect, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
            y += height > 36 ? height : 36;
        }
        if (end == text.size()) break;
        start = end + 1;
    }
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
    if (msg == kCue) {
        std::wstring cue;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            cue = g_cue;
            g_cue.clear();
        }
        Speak(cue);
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
            std::wstring text;
            {
                std::lock_guard<std::mutex> lock(g_mu);
                text = g_text;
            }
            Place(hwnd, text);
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

void ShowNote(const std::string& title, const std::string& body, bool speak) {
    Ensure();
    const std::wstring card = Widen(body);
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_title = title;
        g_text = card;
        g_speak = speak ? Widen(title) : std::wstring();
        g_visible = true;
        g_hideAt = g_hold ? 0 : WordHideAt();
        g_shown.clear();
    }
    if (g_hwnd) PostMessageW(g_hwnd, kShow, 0, 0);
}

void SetFooter(const std::string& footer) {
    std::string title;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        if (!g_visible || g_title.empty()) return;
        title = g_title;
    }
    Ensure();
    std::string body = Card(title);
    if (!footer.empty()) {
        body += "\n";
        body += footer;
    }
    const std::wstring card = Widen(body);
    {
        std::lock_guard<std::mutex> lock(g_mu);
        if (!g_visible || g_title != title) return;
        g_text = card;
        g_speak.clear();
    }
    if (g_hwnd) PostMessageW(g_hwnd, kShow, 0, 0);
}

void SpeakCue(const std::wstring& line, bool correct) {
    Ensure();
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_cue = line;
        g_speak.clear();
    }
    MessageBeep(correct ? MB_OK : MB_ICONHAND);
    if (g_hwnd) PostMessageW(g_hwnd, kCue, 0, 0);
}

void Cue(bool correct, const std::string& answer) {
    std::wstring line = correct ? L"Correct" : L"Wrong";
    if (!answer.empty()) {
        line += L". ";
        line += Widen(answer);
    }
    SpeakCue(line, correct);
}

void CuePronounce(bool correct, const std::string& answer) {
    std::wstring line = correct ? L"Correct pronunciation" : L"Wrong pronunciation";
    if (!answer.empty()) {
        line += L". ";
        line += Widen(answer);
    }
    SpeakCue(line, correct);
}

void Hold(bool hold) {
    std::lock_guard<std::mutex> lock(g_mu);
    g_hold = hold;
    if (hold) g_hideAt = 0;
}

void ResetTimer() {
    std::lock_guard<std::mutex> lock(g_mu);
    if (g_visible) g_hideAt = WordHideAt();
}

int Favorite() {
    if (!Visible() || g_shown.empty()) return -1;
    const std::string title = g_title;
    std::string phrase = Phrase(Words(title));
    if (phrase.empty()) return -1;
    for (char& c : phrase) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    if (fav::Has(phrase)) {
        if (!fav::Change({}, {phrase})) {
            ShowNote(title, "取消收藏失败，请检查文件是否被占用。\nF5 关闭", false);
            return -1;
        }
        Publish(title, false);
        return 1;
    }
    const Gloss gloss = dict::Lookup(phrase);
    ::Favorite item;
    item.word = phrase;
    item.level = gloss.level;
    item.pos = gloss.pos;
    item.phonetic = gloss.phonetic;
    item.chinese = gloss.chinese;
    item.object = title;
    const int added = fav::Add(item);
    const bool failed = added < 0;
    const bool progressFailed = added == 1 && !review::RememberNew(item.word);
    if (failed || progressFailed) {
        ShowNote(title, failed ? "收藏保存失败，请检查文件是否被占用。\nF5 关闭"
                               : "已收藏，但复习进度保存失败。\n请检查文件后按 F11。\nF5 关闭", false);
        return -1;
    }
    Publish(title, false);
    return added;
}

int Highlight() {
    if (!Visible() || g_title.empty() || g_shown.empty()) return -1;
    const std::string title = g_title;
    const int changed = highlight::Has(title) ? highlight::Remove(title) : highlight::Add(title);
    if (changed < 0) {
        ShowNote(title, "重点名单保存失败，请检查文件是否被占用。\nF5 关闭", false);
        return -1;
    }
    Publish(title, false);
    return changed;
}

int Ignore() {
    if (!Visible() || g_title.empty() || g_shown.empty()) return -1;
    const std::string title = g_title;
    const std::string phrase = Phrase(Words(title));
    if (phrase.empty()) return -1;
    const int changed = ignore::Hides(title) ? ignore::Remove(title) : ignore::Add(phrase);
    if (changed < 0) {
        ShowNote(title, "忽略名单保存失败，请检查文件是否被占用。\nF5 关闭", false);
        return -1;
    }
    Publish(title, false);
    return changed;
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

bool Occupies(float& x0, float& y0, float& x1, float& y1) {
    std::lock_guard<std::mutex> lock(g_mu);
    if (!g_visible || !g_hasPlace) return false;
    const float width = static_cast<float>(g_game.right - g_game.left);
    const float height = static_cast<float>(g_game.bottom - g_game.top);
    if (width < 1.0f || height < 1.0f) return false;
    x0 = static_cast<float>(g_card.left - g_game.left) / width;
    y0 = static_cast<float>(g_card.top - g_game.top) / height;
    x1 = static_cast<float>(g_card.right - g_game.left) / width;
    y1 = static_cast<float>(g_card.bottom - g_game.top) / height;
    return x1 > x0 && y1 > y0;
}

std::string Title() {
    std::lock_guard<std::mutex> lock(g_mu);
    return g_title;
}

}  // namespace gloss
