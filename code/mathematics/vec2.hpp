#pragma once

namespace math
{
    struct vec2
    {
        // TODO move it into mathematics module
        // TODO make this inside the header
        [[nodiscard]] vec2 operator+(const vec2& other) const;
        [[nodiscard]] vec2 operator-(const vec2& other) const;
        [[nodiscard]] vec2 operator*(float scalar)      const;

        // TODO move this at the start
        float x { }; // TODO without { }
        float y { }; // TODO without { }
    };
}
