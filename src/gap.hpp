#pragma once

#include <cmath>

// lx, ly, lz is the player origin in the object's local space.
// The box is the model bounds. The player counts as a capsule, so standing
// against a wide or short prop reports the gap to the surface, not the center.
inline float SurfaceGap(float lx, float ly, float lz, float minX, float minY, float minZ, float maxX,
                         float maxY, float maxZ) {
    const float cx = lx < minX ? minX : (lx > maxX ? maxX : lx);
    const float cy = ly < minY ? minY : (ly > maxY ? maxY : ly);
    const float cz = lz < minZ ? minZ : (lz > maxZ ? maxZ : lz);
    const float dx = lx - cx;
    const float dy = ly - cy;
    const float dz = lz - cz;
    const float pedRadius = 0.30f;
    const float pedReach = 1.05f;
    float horiz = std::sqrt(dx * dx + dy * dy) - pedRadius;
    if (horiz < 0.0f) horiz = 0.0f;
    float vert = std::fabs(dz) - pedReach;
    if (vert < 0.0f) vert = 0.0f;
    if (horiz == 0.0f && vert == 0.0f) return 0.0f;
    return std::sqrt(horiz * horiz + vert * vert);
}
