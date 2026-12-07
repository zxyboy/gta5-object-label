#pragma once

#include <string>

namespace reload {

// Remember the data files as they are now. Call after the first load.
void Start(const std::wstring& directory);

// Call once per frame on the script thread. Notices edited files, rebuilds the
// dictionary and model names on a worker thread, and swaps them in when ready.
void Poll();

// Text to show on the status line after a reload, empty when there is nothing new.
std::string Notice();

}  // namespace reload
