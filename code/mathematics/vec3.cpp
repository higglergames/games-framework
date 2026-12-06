#include "vec3.hpp"

namespace math
{
    vec3 vec3::operator+(const vec3& other) const
    {
        return { x + other.x, y + other.y, z + other.z };
    }

    vec3 vec3::operator-(const vec3& other) const
    {
        return { x - other.x, y - other.y, z - other.z };
    }

    vec3 vec3::operator*(float scalar) const
    {
        return { x * scalar, y * scalar, z * scalar };
    }

    float vec3::length() const
    {
        return std::sqrt(dot(*this, *this));
    }

    vec3 vec3::normalized() const
    {
        const float vector_length = length();

        if (vector_length == 0.0f)
        {
            return *this;
        }

        return *this * (1.0f / vector_length);
    }

    float vec3::dot(const vec3& a, const vec3& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    vec3 vec3::cross(const vec3& a, const vec3& b)
    {
        return
        {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }
}
