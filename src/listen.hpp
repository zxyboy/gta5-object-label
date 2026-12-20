#pragma once

#include <string>

namespace speech {

struct Result {
    std::string text;
    std::string error;
};

// Script-thread API. Finish allows the recognizer to deliver its final event;
// Cancel discards the entire pass, even if the worker has already finished.
bool Begin();
bool Ready();
void Finish();
bool Take(Result& result);
void Cancel();

}  // namespace speech
