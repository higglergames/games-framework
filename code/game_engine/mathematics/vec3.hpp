#pragma once

namespace math
{
    // The operations are defined here, inline, so that loops using them don't pay for a call each.
    struct vec3
    {
        [[nodiscard]] constexpr vec3 operator+(const vec3& other) const
        {
            return { x + other.x, y + other.y, z + other.z };
        }

        [[nodiscard]] constexpr vec3 operator-(const vec3& other) const
        {
            return { x - other.x, y - other.y, z - other.z };
        }

        [[nodiscard]] constexpr vec3 operator*(const float scalar) const
        {
            return { x * scalar, y * scalar, z * scalar };
        }

        // Not constexpr, since std::sqrt only is from C++26.
        [[nodiscard]] float length() const
        {
            return std::sqrt(dot(*this, *this));
        }

        // The vector at length 1. A zero vector stays as it is.
        [[nodiscard]] vec3 normalized() const
        {
            const float vector_length = length();

            if (vector_length == 0.0f)
            {
                return *this;
            }

            return *this * (1.0f / vector_length);
        }

        [[nodiscard]] static constexpr float dot(const vec3& a, const vec3& b) // TODO this should be part of some other file? why not
        {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        }

        [[nodiscard]] static constexpr vec3 cross(const vec3& a, const vec3& b)
        {
            return
            {
                a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x
            };
        }

        // TODO move this at the start of the struct without { }
        float x { };
        float y { };
        float z { };
    };
}
