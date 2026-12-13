#include "draw.hpp"

#include "gloss.hpp"
#include "natives.hpp"

#include <algorithm>
#include <string>
#include <vector>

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

struct Band {
    float left = 0.012f;
    float top = 0.012f;
    float right = 0.42f;
    float bottom = 0.07f;
};

Band g_status;

std::vector<std::string> Wrap(const std::string& text, int font, float scale, float maxWidth) {
    std::vector<std::string> lines;
    std::string line;
    std::string word;
    auto take = [&](const std::string& piece) {
        if (piece.empty()) return;
        if (line.empty()) {
            line = piece;
            return;
        }
        const std::string trial = line + " " + piece;
        if (nat::TextWidth(trial.c_str(), font, scale) > maxWidth) {
            lines.push_back(line);
            line = piece;
        } else {
            line = trial;
        }
    };
    for (char c : text) {
        if (c == ' ') {
            take(word);
            word.clear();
        } else {
            word.push_back(c);
        }
    }
    take(word);
    if (!line.empty()) lines.push_back(line);
    if (lines.size() > 4) lines.resize(4);
    return lines;
}

bool Hits(float x, float top, float width, float height, const Band& band) {
    const float left = x - width * 0.5f;
    const float right = x + width * 0.5f;
    const float bottom = top + height;
    return right > band.left && left < band.right && bottom > band.top && top < band.bottom;
}

void Avoid(float& x, float& top, float width, float height, const Band& band, bool preferDown) {
    if (!Hits(x, top, width, height, band)) return;
    if (preferDown) {
        top = band.bottom + 0.004f;
        return;
    }
    x = band.left - 0.006f - width * 0.5f;
    if (Hits(x, top, width, height, band)) top = band.bottom + 0.004f;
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
    if (label.kind == 4) {
        r = 255;
        g = 196;
        b = 140;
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
    float top = label.y - height - 0.006f;
    Avoid(x, top, width, height, g_status, true);
    float gx0 = 0.0f, gy0 = 0.0f, gx1 = 0.0f, gy1 = 0.0f;
    if (gloss::Occupies(gx0, gy0, gx1, gy1)) {
        Band glossBand;
        glossBand.left = gx0;
        glossBand.top = gy0;
        glossBand.right = gx1;
        glossBand.bottom = gy1;
        Avoid(x, top, width, height, glossBand, false);
    }
    x = std::clamp(x, half + 0.004f, 1.0f - half - 0.004f);
    top = std::clamp(top, 0.008f, 0.90f);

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
    // The word card starts 14% down the right edge. Sit this bar just above it.
    const float maxWidth = 0.36f;
    const float primaryScale = 0.28f;
    const float secondaryScale = 0.24f;
    const float lineGap = 0.016f;
    const std::vector<std::string> primaryLines = Wrap(primary, 4, primaryScale, maxWidth);
    const std::vector<std::string> secondaryLines = Wrap(secondary, 4, secondaryScale, maxWidth);
    float width = 0.0f;
    for (const std::string& line : primaryLines) {
        width = std::max(width, nat::TextWidth(Clean(line).c_str(), 4, primaryScale));
    }
    for (const std::string& line : secondaryLines) {
        width = std::max(width, nat::TextWidth(Clean(line).c_str(), 4, secondaryScale));
    }
    width = std::min(width, maxWidth);
    const float height = 0.002f + (primaryLines.size() + secondaryLines.size()) * lineGap;
    float right = 0.990f;
    float cardTop = 0.140f;
    float gx0 = 0.0f;
    float gy0 = 0.0f;
    float gx1 = 0.0f;
    float gy1 = 0.0f;
    if (gloss::Occupies(gx0, gy0, gx1, gy1)) {
        right = gx1;
        cardTop = gy0;
    }
    const float y = std::max(0.012f, cardTop - 0.008f - height);
    const float x = right - width - 0.006f;
    nat::Rect(x + width * 0.5f, y + height * 0.5f, width + 0.012f, height, 8, 10, 14, 150);
    float cursor = y;
    for (const std::string& line : primaryLines) {
        DrawLine(line, x, cursor, 4, primaryScale, 255, 244, 220, 240, false);
        cursor += lineGap;
    }
    for (const std::string& line : secondaryLines) {
        DrawLine(line, x, cursor, 4, secondaryScale, 190, 190, 190, 230, false);
        cursor += lineGap;
    }
    g_status.left = x - 0.006f;
    g_status.top = y;
    g_status.right = right;
    g_status.bottom = y + height;
}

void Corner(const std::string& text) {
    if (text.empty()) return;
    const std::string safe = Clean(text);
    const float scale = 0.32f;
    const float width = std::min(nat::TextWidth(safe.c_str(), 4, scale), 0.40f);
    const float padX = 0.008f;
    const float height = 0.028f;
    const float right = 0.988f;
    const float bottom = 0.962f;
    const float boxW = width + padX * 2.0f;
    const float x = right - boxW * 0.5f;
    nat::Rect(x, bottom - height * 0.5f, boxW, height, 8, 10, 14, 160);
    DrawLine(safe, x, bottom - height + 0.004f, 4, scale, 255, 236, 214, 230, true);
}

}  // namespace draw
