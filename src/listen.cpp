#include "listen.hpp"

#include "asr.hpp"
#include "config.hpp"
#include "log.hpp"

#include <windows.h>
#include <sapi.h>
#include <sperror.h>

#include <atomic>
#include <cwchar>
#include <memory>
#include <fstream>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

namespace speech {
namespace {

struct Pass {
    std::atomic<bool> cancelled{false};
    std::atomic<bool> ready{false};
    std::atomic<ULONGLONG> released{0};
    std::atomic<bool> done{false};
    Result result;
};

// Only the script thread accesses g_pass. Workers publish to their own pass.
std::shared_ptr<Pass> g_pass;
std::mutex g_engineMu;
std::string g_engine = "ASR ...";

void SetEngine(const char* name) {
    std::lock_guard<std::mutex> lock(g_engineMu);
    if (g_engine == name) return;
    g_engine = name;
    modlog::Write(std::string("speech: ") + name);
}

struct Release {
    void operator()(IUnknown* p) const { p->Release(); }
};

template <class T>
using Com = std::unique_ptr<T, Release>;

std::string Narrow(const wchar_t* text) {
    if (!text || !text[0]) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) return {};
    std::string out(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), size, nullptr, nullptr);
    out.pop_back();
    return out;
}

bool SelectEnglish(ISpRecognizer* recognizer) {
    ISpObjectTokenCategory* raw = nullptr;
    if (FAILED(CoCreateInstance(CLSID_SpObjectTokenCategory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_ISpObjectTokenCategory, reinterpret_cast<void**>(&raw)))) return false;
    Com<ISpObjectTokenCategory> category(raw);
    if (FAILED(category->SetId(SPCAT_RECOGNIZERS, FALSE))) return false;
    IEnumSpObjectTokens* list = nullptr;
    if (FAILED(category->EnumTokens(nullptr, L"Language=409", &list))) return false;
    Com<IEnumSpObjectTokens> tokens(list);
    ISpObjectToken* token = nullptr;
    ULONG fetched = 0;
    while (tokens->Next(1, &token, &fetched) == S_OK && fetched == 1) {
        Com<ISpObjectToken> engine(token);
        ISpDataKey* attributes = nullptr;
        if (FAILED(engine->OpenKey(L"Attributes", &attributes))) continue;
        Com<ISpDataKey> key(attributes);
        wchar_t* language = nullptr;
        if (FAILED(key->GetStringValue(L"Language", &language)) || !language) continue;
        const auto lang = static_cast<LANGID>(std::wcstoul(language, nullptr, 16));
        CoTaskMemFree(language);
        if (PRIMARYLANGID(lang) == LANG_ENGLISH && SUCCEEDED(recognizer->SetRecognizer(engine.get())))
            return true;
    }
    return false;
}

Result Recognize(Pass& pass) {
    ISpRecognizer* raw = nullptr;
    if (FAILED(CoCreateInstance(CLSID_SpInprocRecognizer, nullptr, CLSCTX_INPROC_SERVER,
                                IID_ISpRecognizer, reinterpret_cast<void**>(&raw))))
        return {{}, "Windows 语音识别不可用"};
    Com<ISpRecognizer> recognizer(raw);
    if (!SelectEnglish(raw)) return {{}, "未找到英语语音识别引擎"};
    if (pass.cancelled.load()) return {};
    ISpAudio* audio = nullptr;
    if (FAILED(CoCreateInstance(CLSID_SpMMAudioIn, nullptr, CLSCTX_ALL, IID_ISpAudio,
                                reinterpret_cast<void**>(&audio)))) return {{}, "无法打开麦克风"};
    Com<ISpAudio> input(audio);
    if (FAILED(recognizer->SetInput(input.get(), TRUE))) return {{}, "请检查麦克风和录音权限"};
    ISpRecoContext* ctx = nullptr;
    if (FAILED(recognizer->CreateRecoContext(&ctx))) return {{}, "语音识别初始化失败"};
    Com<ISpRecoContext> context(ctx);
    const auto interest = SPFEI(SPEI_RECOGNITION);
    if (FAILED(context->SetNotifyWin32Event()) || FAILED(context->SetInterest(interest, interest)))
        return {{}, "无法接收语音结果"};
    const HANDLE event = context->GetNotifyEventHandle();
    ISpRecoGrammar* gram = nullptr;
    if (!event || event == INVALID_HANDLE_VALUE || FAILED(context->CreateGrammar(1, &gram)))
        return {{}, "无法创建英语听写规则"};
    Com<ISpRecoGrammar> grammar(gram);
    // An answer-only grammar can turn an unrelated utterance into a correct answer.
    if (FAILED(grammar->LoadDictation(nullptr, SPLO_STATIC))) return {{}, "英语听写不可用"};
    // Dictation opens the recording device here. SetInput can succeed even when
    // Windows has no active microphone, and activation then fails with "not found".
    const HRESULT dictation = grammar->SetDictationState(SPRS_ACTIVE);
    if (FAILED(dictation)) {
        if (dictation == HRESULT_FROM_WIN32(ERROR_NOT_FOUND) || dictation == SPERR_NOT_FOUND)
            return {{}, "没有检测到麦克风。请插入耳机或麦克风，并在 Windows 声音设置里选为输入设备"};
        return {{}, "无法打开麦克风，请检查录音设备是否被占用"};
    }
    if (FAILED(recognizer->SetRecoState(SPRST_ACTIVE))) return {{}, "英语听写不可用"};
    if (pass.released.load()) return {{}, "请等到显示“正在听”再说话"};
    pass.ready.store(true);
    const auto deadline = GetTickCount64() + 10000;
    while (!pass.cancelled.load() && GetTickCount64() < deadline) {
        // SAPI often emits the final result only after the speaker goes quiet.
        const auto released = pass.released.load();
        if (released && GetTickCount64() >= released + 1000) break;
        const DWORD wait = WaitForSingleObject(event, 40);
        if (wait == WAIT_FAILED) return {{}, "语音识别中断"};
        if (wait != WAIT_OBJECT_0) continue;
        SPEVENT ev{};
        ULONG fetched = 0;
        while (context->GetEvents(1, &ev, &fetched) == S_OK && fetched == 1) {
            if (ev.eEventId != SPEI_RECOGNITION) continue;
            Com<ISpRecoResult> result(reinterpret_cast<ISpRecoResult*>(ev.lParam));
            if (!result) continue;
            wchar_t* text = nullptr;
            constexpr auto whole = static_cast<ULONG>(SP_GETWHOLEPHRASE);
            if (FAILED(result->GetText(whole, whole, TRUE, &text, nullptr)) || !text) continue;
            std::string heard = Narrow(text);
            CoTaskMemFree(text);
            if (!heard.empty()) return {std::move(heard), {}};
        }
    }
    return {{}, "没有听清"};
}

std::wstring g_speechDir;

bool PreferWindows() { return config::Get().asr == "windows"; }

std::string ReadKeyFile(const std::wstring& path) {
    std::ifstream in(path);
    if (!in) return {};
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && static_cast<unsigned char>(line[0]) == 0xEF && line.size() >= 3)
            line.erase(0, 3);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        size_t start = 0;
        while (start < line.size() && line[start] == ' ') ++start;
        line = line.substr(start);
        if (!line.empty() && line[0] != '#') return line;
    }
    return {};
}

void RefreshDeepgramKey() {
    char env[512]{};
    const DWORD n = GetEnvironmentVariableA("DEEPGRAM_API_KEY", env, sizeof(env));
    if (n > 0 && n < sizeof(env)) {
        asr::SetDeepgramKey(env);
        return;
    }
    std::string key = ReadKeyFile(g_speechDir + L"ObjectLabel.deepgram.txt");
    if (key.empty()) key = ReadKeyFile(g_speechDir + L"asr\\deepgram.key");
    asr::SetDeepgramKey(key);
}

void ApplyPreference() {
    RefreshDeepgramKey();
    asr::SetPreference(PreferWindows() ? "auto" : config::Get().asr);
}

void Run(std::shared_ptr<Pass> pass) {
    asr::Control control{pass->cancelled, pass->ready, pass->released};
    asr::Result whisper;
    if (!PreferWindows() && asr::TryListen(control, whisper)) {
        SetEngine(asr::WorkerEngine().c_str());
        pass->result = {std::move(whisper.text), std::move(whisper.error)};
        pass->done.store(true);
        return;
    }
    SetEngine("Windows");
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(com)) {
        pass->result = Recognize(*pass);
        CoUninitialize();
    } else {
        pass->result.error = "语音组件初始化失败";
    }
    pass->done.store(true);
}

}  // namespace

void Load(const std::wstring& directory) {
    g_speechDir = directory;
    asr::SetDirectory(directory);
    ApplyPreference();
    Warmup();
}

void Reload() {
    ApplyPreference();
    Warmup();
}

void Warmup() {
    if (PreferWindows()) {
        SetEngine("Windows");
        return;
    }
    try {
        std::thread([] {
            SetEngine(asr::Ensure() ? asr::WorkerEngine().c_str() : "Windows");
        }).detach();
    } catch (const std::system_error&) {
    }
}

std::string Engine() {
    std::lock_guard<std::mutex> lock(g_engineMu);
    return g_engine;
}

bool Begin() {
    if (g_pass) return false;
    g_pass = std::make_shared<Pass>();
    try {
        std::thread(Run, g_pass).detach();
    } catch (const std::system_error&) {
        g_pass.reset();
        return false;
    }
    return true;
}

bool Ready() { return g_pass && g_pass->ready.load(); }

void Finish() {
    if (g_pass) g_pass->released.store(GetTickCount64());
}

bool Take(Result& result) {
    if (!g_pass || !g_pass->done.load()) return false;
    // Do not speak the answer or grade a completed utterance while the key is held.
    if (!g_pass->result.text.empty() && !g_pass->released.load()) return false;
    result = std::move(g_pass->result);
    g_pass.reset();
    return true;
}

void Cancel() {
    if (g_pass) g_pass->cancelled.store(true);
    g_pass.reset();
}

}  // namespace speech
