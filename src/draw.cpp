#include "draw.hpp"

#include "config.hpp"
#include "gloss.hpp"
#include "natives.hpp"

#include <algorithm>
#include <cmath>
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
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
};

Band g_status;
Band g_help;

std::vector<std::string> Wrap(const std::string& text, int font, float scale, float maxWidth, int maxLines) {
    std::vector<std::string> lines;
    std::string line;
    std::string word;
    auto push = [&]() {
        if (line.empty() || static_cast<int>(lines.size()) >= maxLines) return;
        lines.push_back(line);
        line.clear();
    };
    auto take = [&](const std::string& piece) {
        if (piece.empty() || static_cast<int>(lines.size()) >= maxLines) return;
        if (line.empty()) {
            line = piece;
            return;
        }
        const std::string trial = line + " " + piece;
        if (nat::TextWidth(trial.c_str(), font, scale) > maxWidth) {
            push();
            if (static_cast<int>(lines.size()) < maxLines) line = piece;
        } else {
            line = trial;
        }
    };
    for (char c : text) {
        if (c == '\n') {
            take(word);
            word.clear();
            push();
        } else if (c == ' ') {
            take(word);
            word.clear();
        } else {
            word.push_back(c);
        }
    }
    take(word);
    push();
    return lines;
}

bool Hits(float x, float top, float width, float height, const Band& band) {
    if (band.right <= band.left) return false;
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
    if (label.highlight) {
        const Settings& cfg = config::Get();
        r = cfg.highlightR;
        g = cfg.highlightG;
        b = cfg.highlightB;
        return;
    }
    if (label.focused) {
        r = 255;
        g = 214;
        b = 96;
        return;
    }
    // Pickups stay recognizable even when the catalog has no English name yet.
    if (label.kind == 5) {
        r = 255;
        g = 72;
        b = 196;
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

float g_screenW = 1920.0f;
float g_screenH = 1080.0f;
int g_depth = 6;
int g_rows = 6;
int g_smoothRows = 6;

// The card and its tail share pixel-aligned edges, never overlapping translucent fills.
void LabelBackground(const WorldLabel& label, float x, float top, float width, float height, int fill) {
    auto paint = [](float cx, float cy, float w, float h, int opacity) {
        if (opacity > 0 && w > 0 && h > 0)
            nat::Rect(cx / g_screenW, cy / g_screenH, w / g_screenW, h / g_screenH, 8, 10, 14, opacity);
    };
    const float left = std::round((x - width * 0.5f) * g_screenW);
    const float right = std::round((x + width * 0.5f) * g_screenW);
    const float upper = std::round(top * g_screenH);
    const float bottom = std::round((top + height) * g_screenH);
    paint((left + right) * 0.5f, (upper + bottom) * 0.5f, right - left, bottom - upper, fill);
    // Use the largest gap outside the card, including when a panel pushes it sideways.
    const float tx = label.x * g_screenW;
    const float ty = label.y * g_screenH;
    const float gapX = std::max(left - tx, tx - right);
    const float gapY = std::max(upper - ty, ty - bottom);
    const bool vertical = gapY >= gapX;
    const float target = vertical ? tx : ty;
    const float start = vertical ? left : upper;
    const float end = vertical ? right : bottom;
    const bool positive = vertical ? ty >= bottom : tx >= right;
    const float edge = vertical ? (positive ? bottom : upper) : (positive ? right : left);
    const float depth = static_cast<float>(g_depth);
    const float inset = std::min((end - start) * 0.5f, std::ceil(depth * 1.5f));
    const float base = std::clamp(target, start + inset, end - inset);
    const float lean = std::clamp((target - base) / std::max(depth, std::max(gapX, gapY)), -0.8f, 0.8f);

    const int rows = label.focused ? g_depth : g_rows;
    const int smoothRows = label.focused ? rows : g_smoothRows;
    const float pitch = depth / static_cast<float>(rows);
    for (int i = 0; i < rows; ++i) {
        const float a = std::round(pitch * static_cast<float>(i));
        const float b = std::round(pitch * static_cast<float>(i + 1));
        const float mid = (a + b) * 0.5f;
        const float along = std::round(base + mid * lean);
        const float across = edge + (positive ? mid : -mid);
        auto span = [&](float radius, int opacity) {
            if (vertical) paint(along, across, radius * 2, b - a, opacity);
            else paint(across, along, b - a, radius * 2, opacity);
        };

        // Flare the shoulders slightly. The outermost pixels get fractional coverage;
        // compensate the inner span for source-over blending so it matches the card.
        const float t = 1.0f - mid / depth;
        const float radius = depth * t * (1.0f + 0.2f * t * t);
        if (i < rows - smoothRows) {
            // At high density, spend the extra antialiasing passes on the tip first.
            span(std::max(1.0f, std::round(radius)), fill);
            continue;
        }
        const float core = std::floor(radius);
        const int fringe = static_cast<int>(std::round((radius - core) * fill));
        span(core + 1.0f, fringe);
        span(core, ((fill - fringe) * 255 + (255 - fringe) / 2) / (255 - fringe));
    }
}

}  // namespace

void BeginWorld(int labelCount) {
    if (labelCount <= 0) return;
    int w = 0, h = 0;
    nat::Call(nat::kGetActualScreenResolution, &w, &h);
    if (w > 0 && h > 0) {
        g_screenW = static_cast<float>(w);
        g_screenH = static_cast<float>(h);
    }
    g_depth = std::clamp(static_cast<int>(std::round(g_screenH / 180.0f)), 4, 14);
    // Distribute the available strips evenly instead of dropping the last labels' tails.
    const int perTail = (360 - labelCount - 2 * g_depth) / labelCount;
    g_rows = std::clamp(perTail, 2, g_depth);
    g_smoothRows = std::clamp(perTail - g_rows, 0, g_rows);
}

void World(const WorldLabel& label) {
    if (label.title.empty()) return;
    const std::string title = Clean(label.title);
    const std::string detail = Clean(label.detail);
    const float titleScale = label.focused || label.highlight ? 0.42f : 0.34f;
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

    const float half = width * 0.5f;
    float x = std::clamp(label.x, half + 0.004f, 1.0f - half - 0.004f);
    const float gap = (static_cast<float>(g_depth) + 1.0f) / g_screenH;
    float top = label.y - height - gap;
    if (top < 0.008f) top = label.y + gap;
    top = std::clamp(top, 0.008f, 0.90f);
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
    // The word card can push a label left into the expanded help panel.
    Avoid(x, top, width, height, g_help, true);

    float fade = 1.0f;
    if (label.maxDist > 0.1f) {
        fade = 1.0f - std::clamp(label.dist / label.maxDist, 0.0f, 1.0f) * 0.28f;
    }
    const int alpha = static_cast<int>(255.0f * fade);
    int r = 255, g = 255, b = 255;
    Colour(label, r, g, b);

    LabelBackground(label, x, top, width, height, static_cast<int>(alpha * 0.62f));
    DrawLine(title, x, top + 0.003f, 4, titleScale, r, g, b, alpha, true);
    if (!detail.empty()) {
        DrawLine(detail, x, top + 0.003f + titleHeight, 0, detailScale, 210, 210, 210,
                 static_cast<int>(alpha * 0.9f), true);
    }
}

namespace {

// place 0: right edge, grow up. place 1: left edge, grow up from a bottom anchor.
Band Panel(const std::string& text, float edge, float anchorY, int place) {
    if (text.empty()) return {};
    const bool help = place == 1;
    const float scale = help ? 0.22f : 0.28f;
    const float lineGap = help ? 0.017f : 0.020f;
    const float maxWidth = help ? 0.30f : 0.36f;
    const auto lines = Wrap(text, 4, scale, maxWidth, help ? 18 : 4);
    float width = 0.0f;
    for (const std::string& line : lines) {
        width = std::max(width, nat::TextWidth(Clean(line).c_str(), 4, scale));
    }
    width = std::min(width, maxWidth) + 0.012f;
    const float height = 0.005f + static_cast<float>(lines.size()) * lineGap;
    const float top = anchorY - height;
    const float left = help ? edge : edge - width;
    const float right = help ? edge + width : edge;
    const Band rect{left, top, right, anchorY};
    nat::Rect((left + right) * 0.5f, top + height * 0.5f, width, height, 8, 10, 14, 160);
    float cursor = top + 0.001f;
    for (const std::string& line : lines) {
        DrawLine(line, left + 0.006f, cursor, 4, scale, help ? 210 : 255, help ? 214 : 244, 220, 240, false);
        cursor += lineGap;
    }
    return rect;
}

}  // namespace

void Status(const std::string& status, const std::string& help, const std::string& notice) {
    // Keep the same anchor even when the definition window is closed.
    constexpr float right = 0.985f;
    constexpr float bottom = 0.132f; // The word card begins at 14% of screen height.
    g_status = Panel(status, right, bottom, 0);
    const float statusTop = g_status.top;
    if (!notice.empty()) {
        const Band message = Panel(notice, right, statusTop - 0.003f, 0);
        g_status.left = std::min(g_status.left, message.left);
        g_status.top = message.top;
    }
    g_help = {};
    if (!help.empty()) {
        // Above the minimap, clear of the street the player is looking at.
        g_help = Panel(help, 0.016f, 0.745f, 1);
    }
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
