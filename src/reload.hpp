#pragma once

#include <string>

namespace reload {

// Call after the first load.
void Start(const std::wstring& directory);

// Ask for a reload of the data files. Safe from the keyboard callback.
void Request();

// Call once per frame on the script thread. Starts a requested reload: the settings
// and favorites are reread at once, the model names and dictionary are rebuilt on a
// worker thread and swapped in when ready.
void Poll();

// Text to show on the status line after a reload, empty when there is nothing new.
std::string Notice();

}  // namespace reload
