#pragma once

#include <atomic>
#include <string>

namespace asr {

struct Control {
    std::atomic<bool>& cancelled;
    std::atomic<bool>& ready;
    std::atomic<unsigned long long>& released;
};

struct Result {
    std::string text;
    std::string error;
};

void SetDirectory(const std::wstring& directory);
// auto, parakeet, sensevoice, qwen3, or whisper. windows is handled by the caller.
void SetPreference(const std::string& preference);
void SetDeepgramKey(const std::string& key);
void Warmup();
// True when the local ASR worker answers on 127.0.0.1.
bool Ensure();
// "parakeet", "sensevoice", "qwen3", "whisper", or "deepgram" after a successful worker handshake.
std::string WorkerEngine();
// True if the local worker handled this pass, even when the transcript is empty.
// False means the worker is missing and the caller should use Windows speech.
bool TryListen(Control& control, Result& result);

}  // namespace asr
