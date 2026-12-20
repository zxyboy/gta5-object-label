#include "log.hpp"
#include "module.hpp"
#include "script.hpp"
#include "shv.hpp"

#include <string>

HMODULE g_module = nullptr;

std::wstring ModuleDirectory() {
    wchar_t buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameW(g_module, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return L".\\";
    std::wstring path(buffer, length);
    const auto slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return L".\\";
    return path.substr(0, slash + 1);
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        if (!shv::Bind()) {
            modlog::Open(ModuleDirectory());
            modlog::Write(std::string("ObjectLabel failed to start: ") + shv::LastError());
            return TRUE;
        }
        shv::KeyboardRegister(&OnKeyboard);
        shv::ScriptRegister(module, &ScriptMain);
    } else if (reason == DLL_PROCESS_DETACH && shv::Ready()) {
        FlushSettings();
        shv::KeyboardUnregister(&OnKeyboard);
        shv::ScriptUnregister(module);
    }
    return TRUE;
}
