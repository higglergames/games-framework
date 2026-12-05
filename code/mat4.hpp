#pragma once

#include "vec3.hpp"

// A 4x4 matrix stored column by column, the layout OpenGL expects. Uses a right-handed coordinate system
// with the camera looking down -z, and OpenGL's -1 to 1 depth range.
struct mat4
{
    [[nodiscard]] static mat4 identity();

    // Moves points by offset.
    [[nodiscard]] static mat4 translation(const vec3& offset);

    // Rotates counter-clockwise around the y axis when seen from above. angle is in radians.
    [[nodiscard]] static mat4 rotation_y(float angle);

    // field_of_view is the vertical angle in radians.
    [[nodiscard]] static mat4 perspective(float field_of_view, float aspect_ratio, float near_plane, float far_plane);

    [[nodiscard]] static mat4 look_at(const vec3& eye, const vec3& target, const vec3& up);

    [[nodiscard]] mat4 operator*(const mat4& other) const;

    [[nodiscard]] float  at(int column, int row) const;
    [[nodiscard]] float& at(int column, int row);

    // Starts as the identity matrix.
    std::array<float, 16> values
    {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
};
