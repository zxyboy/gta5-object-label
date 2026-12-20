#pragma once

#include <string>

namespace gloss {

void Show(const std::string& title);
void ShowNote(const std::string& title, const std::string& body, bool speak);
void Hold(bool hold);
void ResetTimer();
int Favorite();
int Ignore();
void Hide();
bool Visible();
std::string Title();
// Screen area of the open definition window, in 0–1 game coordinates.
bool Occupies(float& x0, float& y0, float& x1, float& y1);

}  // namespace gloss
