#pragma once

#include "core/vec3.hpp"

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
        [[nodiscard]] static mat4 translation(const core::vec3& offset);

        // Stretches along each axis by factors.
        [[nodiscard]] static mat4 scaling(const core::vec3& factors);

        // Rotates counter-clockwise around the y axis when seen from above. angle is in radians.
        [[nodiscard]] static mat4 rotation_y(float angle);

        // Rotates counter-clockwise around axis when seen from where it points, looking back. axis must have
        // length 1, and angle is in radians.
        [[nodiscard]] static mat4 rotation(const core::vec3& axis, float angle);

        // field_of_view is the vertical angle in radians.
        [[nodiscard]] static mat4 perspective(float field_of_view, float aspect_ratio, float near_plane, float far_plane);

        // Projects without perspective: everything between left and right, bottom and top, and near_plane and
        // far_plane in front of the camera fills the screen, at the same size whatever its distance.
        [[nodiscard]] static mat4 orthographic(float left, float right, float bottom, float top, float near_plane, float far_plane);

        [[nodiscard]] static mat4 look_at(const core::vec3& eye, const core::vec3& target, const core::vec3& up);

        [[nodiscard]] mat4 operator*(const mat4& other) const;

        // The matrix that undoes this one, for any mix of moves, rotations and scalings by factors other than 0.
        // Nothing if there isn't one: when the matrix flattens space, such as a scaling by 0, or so nearly that the
        // result would be mostly rounding error or not finite. Meant for matrices without perspective.
        // INFO nothing calls it yet. It is kept, as inverses are common in an engine, such as for picking or
        // world-to-object space.
        [[nodiscard, maybe_unused]] std::optional<mat4> inverse() const;

        // The matrix with its rows and columns swapped.
        // INFO nothing calls it yet. It is kept, as transposes are common in an engine, such as for the normal
        // matrix of a general transform.
        [[nodiscard, maybe_unused]] mat4 transpose() const;

        // The matrix that turns normals with the surfaces this one moves, which keeps them at right angles to
        // their surface when the scaling differs along the axes. It points them the way the inverse transpose of
        // the top left 3x3 does but isn't divided by the determinant, so normals need normalizing after it. In
        // return it works for any matrix: one that flattens space gives normals at right angles to the flat
        // surface. The last row and column are the identity's, since a normal is a direction and isn't moved.
        [[nodiscard]] mat4 normal_matrix() const;

        // Whether it turns space inside out, as a mirror does, such as by scaling by -1 along one axis: the top left
        // 3x3's determinant is negative. A shape it moves then winds the other way round.
        [[nodiscard]] bool mirrors() const;

        // These last few are defined here, inline, so that loops using them don't pay for a call each.

        // Applies the matrix to a point, which moves it. Meant for matrices without perspective.
        [[nodiscard]] constexpr core::vec3 transform_point(const core::vec3& point) const
        {
            // The point is (x, y, z, 1), so the last column moves it.
            return
            {
                (*this)[0, 0] * point.x + (*this)[1, 0] * point.y + (*this)[2, 0] * point.z + (*this)[3, 0],
                (*this)[0, 1] * point.x + (*this)[1, 1] * point.y + (*this)[2, 1] * point.z + (*this)[3, 1],
                (*this)[0, 2] * point.x + (*this)[1, 2] * point.y + (*this)[2, 2] * point.z + (*this)[3, 2]
            };
        }

        // Applies the matrix to a direction, which rotates and scales it but doesn't move it.
        [[nodiscard]] constexpr core::vec3 transform_direction(const core::vec3& direction) const
        {
            // The direction is (x, y, z, 0), so the last column has no effect.
            return
            {
                (*this)[0, 0] * direction.x + (*this)[1, 0] * direction.y + (*this)[2, 0] * direction.z,
                (*this)[0, 1] * direction.x + (*this)[1, 1] * direction.y + (*this)[2, 1] * direction.z,
                (*this)[0, 2] * direction.x + (*this)[1, 2] * direction.y + (*this)[2, 2] * direction.z
            };
        }

        // The value in the given column and row, written as matrix[column, row].
        [[nodiscard]] constexpr float operator[](const int column, const int row) const
        {
            return values[static_cast<std::size_t>(column * 4 + row)];
        }

        [[nodiscard]] constexpr float& operator[](const int column, const int row)
        {
            return values[static_cast<std::size_t>(column * 4 + row)];
        }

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
