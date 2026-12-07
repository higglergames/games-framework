#include "vec2.hpp"

namespace math
{
    vec2 vec2::operator+(const vec2& other) const
    {
        return { x + other.x, y + other.y };
    }

    vec2 vec2::operator-(const vec2& other) const
    {
        return { x - other.x, y - other.y };
    }

    vec2 vec2::operator*(const float scalar) const
    {
        return { x * scalar, y * scalar };
    }
}
