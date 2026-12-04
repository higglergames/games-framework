#include "vector3.hpp"

#include <cmath>

Vector3 Vector3::operator+(const Vector3& other) const
{
    return { x + other.x, y + other.y, z + other.z };
}

Vector3 Vector3::operator-(const Vector3& other) const
{
    return { x - other.x, y - other.y, z - other.z };
}

Vector3 Vector3::operator*(float scalar) const
{
    return { x * scalar, y * scalar, z * scalar };
}

float Vector3::length() const
{
    return std::sqrt(dot(*this, *this));
}

Vector3 Vector3::normalized() const
{
    const float vector_length = length();

    if (vector_length == 0.0f)
    {
        return *this;
    }

    return *this * (1.0f / vector_length);
}

float Vector3::dot(const Vector3& a, const Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 Vector3::cross(const Vector3& a, const Vector3& b)
{
    return
    {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}
