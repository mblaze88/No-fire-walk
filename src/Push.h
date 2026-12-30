#pragma once
#include <cmath>
#include <vector>

struct Fire
{
    float x, y, z, radius;
};

inline constexpr float kBelow = 100.f;  // how far under the fire it still blocks
inline constexpr float kAbove = 110.f;  // how far over it (a jump must not clear it)

// Moves (x, y) out of every fire circle. Returns true if the position changed.
inline bool PushOut(const std::vector<Fire>& fires, float& x, float& y, float z)
{
    bool moved = false;
    // Several passes, because leaving one circle can put the player into a neighbour.
    for (int pass = 0; pass < 32; ++pass) {
        bool hit = false;
        for (const auto& f : fires) {
            if (z < f.z - kBelow || z > f.z + kAbove) continue;
            const float dx = x - f.x, dy = y - f.y;
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist >= f.radius - 0.01f) continue;
            if (dist < 0.001f) {
                x = f.x + f.radius;
            } else {
                x = f.x + dx / dist * f.radius;
                y = f.y + dy / dist * f.radius;
            }
            hit = moved = true;
        }
        if (!hit) break;
    }
    return moved;
}
