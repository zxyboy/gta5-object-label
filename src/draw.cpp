#include "draw.hpp"

#include "natives.hpp"

#include <algorithm>
#include <string>

namespace draw {
namespace {

std::string Clean(std::string text) {
    for (char& c : text) {
        if (c == '~') c = '-';
    }
    // One text component holds at most 99 characters.
    if (text.size() > 98) text.resize(98);
    return text;
}

void Style(int font, float scale, int r, int g, int b, int a, bool centre) {
    nat::TextFont(font);
    nat::TextScale(scale);
    nat::TextColour(r, g, b, a);
    nat::TextCentre(centre);
    nat::TextOutline();
    nat::TextShadow();
    nat::TextWrap();
}

void DrawLine(const std::string& text, float x, float y, int font, float scale, int r, int g, int b,
              int a, bool centre) {
    if (text.empty()) return;
    const std::string safe = Clean(text);
    Style(font, scale, r, g, b, a, centre);
    nat::TextBegin();
    nat::TextAdd(safe.c_str());
    nat::TextEnd(x, y);
}

void Colour(const WorldLabel& label, int& r, int& g, int& b) {
    if (label.focused) {
        r = 255;
        g = 214;
        b = 96;
        return;
    }
    if (!label.known) {
        r = 196;
        g = 196;
        b = 196;
        return;
    }
    if (label.kind == 2) {
        r = 176;
        g = 216;
        b = 255;
        return;
    }
    if (label.kind == 1) {
        r = 176;
        g = 228;
        b = 176;
        return;
    }
    r = 255;
    g = 236;
    b = 214;
}

}  // namespace

void World(const WorldLabel& label) {
    if (label.title.empty()) return;
    const std::string title = Clean(label.title);
    const std::string detail = Clean(label.detail);
    const float titleScale = label.focused ? 0.42f : 0.34f;
    const float detailScale = 0.26f;
    float width = nat::TextWidth(title.c_str(), 4, titleScale);
    if (!detail.empty()) {
        width = std::max(width, nat::TextWidth(detail.c_str(), 0, detailScale));
    }
    width += 0.014f;
    width = std::clamp(width, 0.045f, 0.48f);

    const float titleHeight = 0.026f;
    const float detailHeight = detail.empty() ? 0.0f : 0.020f;
    const float pad = 0.006f;
    const float height = pad + titleHeight + detailHeight + pad * 0.35f;

    float x = label.x;
    const float half = width * 0.5f;
    x = std::clamp(x, half + 0.004f, 1.0f - half - 0.004f);
    float top = label.y - height - 0.006f;
    if (top < 0.008f) top = 0.008f;

    float fade = 1.0f;
    if (label.maxDist > 0.1f) {
        fade = 1.0f - std::clamp(label.dist / label.maxDist, 0.0f, 1.0f) * 0.28f;
    }
    const int alpha = static_cast<int>(255.0f * fade);
    int r = 255, g = 255, b = 255;
    Colour(label, r, g, b);

    nat::Rect(x, top + height * 0.5f, width, height, 8, 10, 14, static_cast<int>(alpha * 0.62f));
    DrawLine(title, x, top + 0.003f, 4, titleScale, r, g, b, alpha, true);
    if (!detail.empty()) {
        DrawLine(detail, x, top + 0.003f + titleHeight, 0, detailScale, 210, 210, 210,
                 static_cast<int>(alpha * 0.9f), true);
    }
}

void Status(const std::string& primary, const std::string& secondary) {
    if (primary.empty() && secondary.empty()) return;
    const float x = 0.015f;
    float y = 0.018f;
    float width = 0.0f;
    if (!primary.empty()) width = std::max(width, nat::TextWidth(Clean(primary).c_str(), 4, 0.34f));
    if (!secondary.empty()) width = std::max(width, nat::TextWidth(Clean(secondary).c_str(), 4, 0.28f));
    const float height = secondary.empty() ? 0.032f : 0.052f;
    nat::Rect(x + width * 0.5f, y + height * 0.42f, width + 0.016f, height, 8, 10, 14, 150);
    if (!primary.empty()) DrawLine(primary, x, y, 4, 0.34f, 255, 244, 220, 240, false);
    if (!secondary.empty()) DrawLine(secondary, x, y + 0.024f, 4, 0.28f, 190, 190, 190, 230, false);
}

}  // namespace draw
