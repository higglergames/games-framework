#pragma once

namespace math
{
    struct vec3
    {
        // TODO make this inside the header
        [[nodiscard]] vec3 operator+(const vec3& other) const;
        [[nodiscard]] vec3 operator-(const vec3& other) const;
        [[nodiscard]] vec3 operator*(float scalar)      const;

        [[nodiscard]] float     length() const;
        [[nodiscard]] vec3  normalized() const;

        [[nodiscard]] static float   dot(const vec3& a, const vec3& b); // TODO this should be part of some other file? why not
        [[nodiscard]] static vec3  cross(const vec3& a, const vec3& b);

        // TODO move this at the start of the struct without { }
        float x { };
        float y { };
        float z { };
    };
}
