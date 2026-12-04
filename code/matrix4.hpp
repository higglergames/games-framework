#pragma once

#include "vector3.hpp"

#include <array>

// A 4x4 matrix stored column by column, the layout OpenGL expects. Uses a right-handed coordinate system
// with the camera looking down -z, and OpenGL's -1 to 1 depth range.
class Matrix4
{
public:
    // Starts as the identity matrix.
    Matrix4();

    [[nodiscard]] static Matrix4 identity();

    // Rotates counter-clockwise around the y axis when seen from above. angle is in radians.
    [[nodiscard]] static Matrix4 rotation_y(float angle);

    // field_of_view is the vertical angle in radians.
    [[nodiscard]] static Matrix4 perspective(float field_of_view, float aspect_ratio, float near_plane, float far_plane);

    [[nodiscard]] static Matrix4 look_at(const Vector3& eye, const Vector3& target, const Vector3& up);

    [[nodiscard]] Matrix4 operator*(const Matrix4& other) const;

    [[nodiscard]] float  at(int column, int row) const;
    [[nodiscard]] float& at(int column, int row);

    [[nodiscard]] const float* data() const;

private:
    std::array<float, 16> m_values { };
};
