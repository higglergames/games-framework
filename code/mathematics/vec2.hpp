#pragma once

namespace math
{
    // The operations are defined here, inline, so that loops using them don't pay for a call each.
    struct vec2
    {
        // TODO move it into mathematics module
        [[nodiscard]] constexpr vec2 operator+(const vec2& other) const
        {
            return { x + other.x, y + other.y };
        }

        [[nodiscard]] constexpr vec2 operator-(const vec2& other) const
        {
            return { x - other.x, y - other.y };
        }

        [[nodiscard]] constexpr vec2 operator*(const float scalar) const
        {
            return { x * scalar, y * scalar };
        }

        // TODO move this at the start
        float x { }; // TODO without { }
        float y { }; // TODO without { }
    };
}
