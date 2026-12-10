#pragma once

#include "vec3.hpp"

namespace math
{
    // A 4x4 matrix stored column by column, the layout OpenGL expects. Uses a right-handed coordinate system
    // with the camera looking down -z, and OpenGL's -1 to 1 depth range.
    // TODO store the columns as a vec4 that uses SIMD once many matrices are multiplied each frame (for example
    //      for skinning or culling many objects). With a few products per frame there is nothing to gain yet.
    struct mat4
    {
        [[nodiscard]] static mat4 identity();

        // Moves points by offset.
        [[nodiscard]] static mat4 translation(const vec3& offset);

        // Stretches along each axis by factors.
        [[nodiscard]] static mat4 scaling(const vec3& factors);

        // Rotates counter-clockwise around the y axis when seen from above. angle is in radians.
        [[nodiscard]] static mat4 rotation_y(float angle);

        // Rotates counter-clockwise around axis when seen from where it points, looking back. axis must have
        // length 1, and angle is in radians.
        [[nodiscard]] static mat4 rotation(const vec3& axis, float angle);

        // field_of_view is the vertical angle in radians.
        [[nodiscard]] static mat4 perspective(float field_of_view, float aspect_ratio, float near_plane, float far_plane);

        // Projects without perspective: everything between left and right, bottom and top, and near_plane and
        // far_plane in front of the camera fills the screen, at the same size whatever its distance.
        [[nodiscard]] static mat4 orthographic(float left, float right, float bottom, float top, float near_plane, float far_plane);

        [[nodiscard]] static mat4 look_at(const vec3& eye, const vec3& target, const vec3& up);

        [[nodiscard]] mat4 operator*(const mat4& other) const;

        // The matrix that undoes this one. It must be invertible, which holds for any mix of moves, rotations
        // and scalings by factors other than 0.
        [[nodiscard]] mat4 inverse() const;

        // The matrix with its rows and columns swapped.
        [[nodiscard]] mat4 transpose() const;

        // The matrix that turns normals with the surfaces this one moves: the inverse transpose of its top left
        // 3x3, which keeps normals at right angles to their surface when the scaling differs along the axes. The
        // last row and column are the identity's, since a normal is a direction and isn't moved. It must be
        // invertible, as for inverse().
        [[nodiscard]] mat4 normal_matrix() const;

        // Applies the matrix to a point, which moves it. Meant for matrices without perspective.
        [[nodiscard]] vec3 transform_point(const vec3& point) const;

        // Applies the matrix to a direction, which rotates and scales it but doesn't move it.
        [[nodiscard]] vec3 transform_direction(const vec3& direction) const;

        // The value in the given column and row, written as matrix[column, row].
        [[nodiscard]] float  operator[](int column, int row) const;
        [[nodiscard]] float& operator[](int column, int row);

        // Starts as the identity matrix.
        std::array<float, 16> values
        {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };
    };
}
