#pragma once
#include "raylib.h"
#include <type_traits>

namespace eleeveon::engine::raylib_compat {
// Raylib 5.5 accepts integer x/y; newer Raylib accepts a Vector2.
// Detect the actual function signature instead of assuming a version or platform.
template<class Draw>
inline void circleGradientWith(Draw draw, Vector2 center, float radius,
                               Color inner, Color outer) {
    if constexpr (std::is_invocable_v<Draw, Vector2, float, Color, Color>) {
        draw(center, radius, inner, outer);
    } else {
        draw(static_cast<int>(center.x), static_cast<int>(center.y), radius, inner, outer);
    }
}
inline void circleGradient(Vector2 center, float radius, Color inner, Color outer) {
    circleGradientWith(&::DrawCircleGradient, center, radius, inner, outer);
}
} // namespace eleeveon::engine::raylib_compat
