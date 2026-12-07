#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

// Script Hook V exports are MSVC x64 C++ names. This mod loads them at
// runtime, so the Script Hook V SDK does not have to be on the build machine.

namespace shv {

using ScriptFn = void (*)();
using KeyboardFn = void (*)(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended,
                            BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);

bool Bind();
bool Ready();
const char* LastError();

void ScriptRegister(HMODULE module, ScriptFn script);
void ScriptUnregister(HMODULE module);
void ScriptWait(DWORD time);

void NativeInit(unsigned long long hash);
void NativePush64(unsigned long long value);
unsigned long long* NativeCall();

int WorldGetAllObjects(int* arr, int count);
int WorldGetAllVehicles(int* arr, int count);
int WorldGetAllPeds(int* arr, int count);
int WorldGetAllPickups(int* arr, int count);

void KeyboardRegister(KeyboardFn handler);
void KeyboardUnregister(KeyboardFn handler);

}  // namespace shv
