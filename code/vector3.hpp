#pragma once

class Vector3
{
public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    [[nodiscard]] Vector3 operator+(const Vector3& other) const;
    [[nodiscard]] Vector3 operator-(const Vector3& other) const;
    [[nodiscard]] Vector3 operator*(float scalar) const;

    [[nodiscard]] float   length() const;
    [[nodiscard]] Vector3 normalized() const;

    [[nodiscard]] static float   dot(const Vector3& a, const Vector3& b);
    [[nodiscard]] static Vector3 cross(const Vector3& a, const Vector3& b);
};
