#include "shv.hpp"

namespace shv {
namespace {

HMODULE g_shv = nullptr;
const char* g_error = "ok";

using ScriptRegister_t = void (*)(HMODULE, ScriptFn);
using ScriptUnregister_t = void (*)(HMODULE);
using ScriptWait_t = void (*)(DWORD);
using NativeInit_t = void (*)(unsigned long long);
using NativePush64_t = void (*)(unsigned long long);
using NativeCall_t = unsigned long long* (*)();
using WorldGet_t = int (*)(int*, int);
using Keyboard_t = void (*)(KeyboardFn);

ScriptRegister_t pScriptRegister = nullptr;
ScriptUnregister_t pScriptUnregister = nullptr;
ScriptWait_t pScriptWait = nullptr;
NativeInit_t pNativeInit = nullptr;
NativePush64_t pNativePush64 = nullptr;
NativeCall_t pNativeCall = nullptr;
WorldGet_t pObjects = nullptr;
WorldGet_t pVehicles = nullptr;
WorldGet_t pPeds = nullptr;
WorldGet_t pPickups = nullptr;
Keyboard_t pKeyOn = nullptr;
Keyboard_t pKeyOff = nullptr;

template <typename T>
bool Load(T& out, const char* name) {
    out = reinterpret_cast<T>(GetProcAddress(g_shv, name));
    return out != nullptr;
}

}  // namespace

bool Bind() {
    if (g_shv) return Ready();
    g_shv = GetModuleHandleW(L"ScriptHookV.dll");
    if (!g_shv) {
        g_error = "ScriptHookV.dll is not loaded";
        return false;
    }

    struct Needed {
        void** slot;
        const char* name;
    };
    const Needed needed[] = {
        {reinterpret_cast<void**>(&pScriptRegister), "?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z"},
        {reinterpret_cast<void**>(&pScriptUnregister), "?scriptUnregister@@YAXPEAUHINSTANCE__@@@Z"},
        {reinterpret_cast<void**>(&pScriptWait), "?scriptWait@@YAXK@Z"},
        {reinterpret_cast<void**>(&pNativeInit), "?nativeInit@@YAX_K@Z"},
        {reinterpret_cast<void**>(&pNativePush64), "?nativePush64@@YAX_K@Z"},
        {reinterpret_cast<void**>(&pNativeCall), "?nativeCall@@YAPEA_KXZ"},
        {reinterpret_cast<void**>(&pObjects), "?worldGetAllObjects@@YAHPEAHH@Z"},
        {reinterpret_cast<void**>(&pVehicles), "?worldGetAllVehicles@@YAHPEAHH@Z"},
        {reinterpret_cast<void**>(&pPeds), "?worldGetAllPeds@@YAHPEAHH@Z"},
        {reinterpret_cast<void**>(&pPickups), "?worldGetAllPickups@@YAHPEAHH@Z"},
    };
    for (const Needed& item : needed) {
        *item.slot = reinterpret_cast<void*>(GetProcAddress(g_shv, item.name));
        if (!*item.slot) {
            g_error = item.name;
            return false;
        }
    }

    Load(pKeyOn, "?keyboardHandlerRegister@@YAXP6AXKGEHHHH@Z@Z");
    Load(pKeyOff, "?keyboardHandlerUnregister@@YAXP6AXKGEHHHH@Z@Z");
    if (!pKeyOn) g_error = "keyboard handler missing; labels still run, keys do not";
    return true;
}

bool Ready() {
    return pScriptRegister && pNativeCall && pObjects;
}

const char* LastError() { return g_error; }

void ScriptRegister(HMODULE module, ScriptFn script) {
    if (pScriptRegister) pScriptRegister(module, script);
}

void ScriptUnregister(HMODULE module) {
    if (pScriptUnregister) pScriptUnregister(module);
}

void ScriptWait(DWORD time) {
    if (pScriptWait) pScriptWait(time);
}

void NativeInit(unsigned long long hash) {
    if (pNativeInit) pNativeInit(hash);
}

void NativePush64(unsigned long long value) {
    if (pNativePush64) pNativePush64(value);
}

unsigned long long* NativeCall() {
    return pNativeCall ? pNativeCall() : nullptr;
}

int WorldGetAllObjects(int* arr, int count) {
    return pObjects ? pObjects(arr, count) : 0;
}

int WorldGetAllVehicles(int* arr, int count) {
    return pVehicles ? pVehicles(arr, count) : 0;
}

int WorldGetAllPeds(int* arr, int count) {
    return pPeds ? pPeds(arr, count) : 0;
}

int WorldGetAllPickups(int* arr, int count) {
    return pPickups ? pPickups(arr, count) : 0;
}

void KeyboardRegister(KeyboardFn handler) {
    if (pKeyOn) pKeyOn(handler);
}

void KeyboardUnregister(KeyboardFn handler) {
    if (pKeyOff) pKeyOff(handler);
}

}  // namespace shv
