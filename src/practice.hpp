#pragma once

#include <string>
#include <vector>

namespace practice {

enum class Mode { Off, Recall, Review, Seek };
enum class Action { Confirm, Correct, Wrong, Talk, Release };

bool Load(const std::wstring& directory);
bool Reload();
void Toggle(Mode mode);
void Handle(Action action, const std::string& focus);
void Tick();
bool Recall();
bool Seeking();
void Nearby(const std::vector<std::string>& titles);
void SetLexicon(const std::vector<std::string>& titles);
bool Busy();
// D-pad right matches E while a question still needs confirm, reveal, or next.
bool RightConfirms();
std::string Status();
void Stop();
void Focus(const std::string& title);

}  // namespace practice
