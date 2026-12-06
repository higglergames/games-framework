#pragma once

namespace math
{
    struct vec3
    {
        [[nodiscard]] vec3 operator+(const vec3& other) const;
        [[nodiscard]] vec3 operator-(const vec3& other) const;
        [[nodiscard]] vec3 operator*(float scalar)      const;

        [[nodiscard]] float length()     const;
        [[nodiscard]] vec3  normalized() const;

        [[nodiscard]] static float dot(const vec3& a, const vec3& b);
        [[nodiscard]] static vec3  cross(const vec3& a, const vec3& b);

        float x { };
        float y { };
        float z { };
    };
}
