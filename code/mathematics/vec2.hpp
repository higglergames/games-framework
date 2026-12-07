#pragma once

namespace math
{
    struct vec2
    {
        [[nodiscard]] vec2 operator+(const vec2& other) const;
        [[nodiscard]] vec2 operator-(const vec2& other) const;
        [[nodiscard]] vec2 operator*(float scalar)      const;

        float x { };
        float y { };
    };
}
