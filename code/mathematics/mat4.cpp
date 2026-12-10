#include "mat4.hpp"

#include "view_axes.hpp"

namespace
{
    // Below this, inverse() treats a matrix as flattening space. Its axes then span less than a millionth of the
    // volume they would at right angles.
    constexpr float MINIMUM_FLATNESS = 1e-6f;
}

namespace math
{
    mat4 mat4::identity()
    {
        return mat4 { };
    }

    mat4 mat4::translation(const vec3& offset)
    {
        mat4 result;

        result[3, 0] = offset.x;
        result[3, 1] = offset.y;
        result[3, 2] = offset.z;

        return result;
    }

    mat4 mat4::scaling(const vec3& factors)
    {
        mat4 result;

        result[0, 0] = factors.x;
        result[1, 1] = factors.y;
        result[2, 2] = factors.z;

        return result;
    }

    mat4 mat4::rotation_y(float angle)
    {
        const float cosine = std::cos(angle);
        const float sine   = std::sin(angle);

        mat4 result;

        result[0, 0] = cosine;
        result[0, 2] = -sine;
        result[2, 0] = sine;
        result[2, 2] = cosine;

        return result;
    }

    mat4 mat4::rotation(const vec3& axis, const float angle)
    {
        const float cosine = std::cos(angle);
        const float sine   = std::sin(angle);

        // Rodrigues' formula: cosine * identity + (1 - cosine) * axis * axis^T + sine * the cross product
        // matrix of axis.
        const float rest = 1.0f - cosine;

        mat4 result;

        result[0, 0] = cosine + rest * axis.x * axis.x;
        result[0, 1] = rest * axis.x * axis.y + sine * axis.z;
        result[0, 2] = rest * axis.x * axis.z - sine * axis.y;

        result[1, 0] = rest * axis.y * axis.x - sine * axis.z;
        result[1, 1] = cosine + rest * axis.y * axis.y;
        result[1, 2] = rest * axis.y * axis.z + sine * axis.x;

        result[2, 0] = rest * axis.z * axis.x + sine * axis.y;
        result[2, 1] = rest * axis.z * axis.y - sine * axis.x;
        result[2, 2] = cosine + rest * axis.z * axis.z;

        return result;
    }

    mat4 mat4::perspective(float field_of_view, float aspect_ratio, float near_plane, float far_plane)
    {
        const float focal_length = 1.0f / std::tan(field_of_view / 2.0f);

        mat4 result;

        result[0, 0] = focal_length / aspect_ratio;
        result[1, 1] = focal_length;
        result[2, 2] = (far_plane + near_plane) / (near_plane - far_plane);
        result[2, 3] = -1.0f;
        result[3, 2] = (2.0f * far_plane * near_plane) / (near_plane - far_plane);
        result[3, 3] = 0.0f;

        return result;
    }

    mat4 mat4::orthographic(const float left, const float right, const float bottom, const float top, const float near_plane, const float far_plane)
    {
        mat4 result;

        // Scales each range to -1 to 1 and moves its middle to 0. The camera looks down -z, so z is flipped.
        result[0, 0] = 2.0f / (right - left);
        result[1, 1] = 2.0f / (top - bottom);
        result[2, 2] = -2.0f / (far_plane - near_plane);
        result[3, 0] = -(right + left) / (right - left);
        result[3, 1] = -(top + bottom) / (top - bottom);
        result[3, 2] = -(far_plane + near_plane) / (far_plane - near_plane);

        return result;
    }

    mat4 mat4::look_at(const vec3& eye, const vec3& target, const vec3& up)
    {
        // view_axes keeps the view whole when it looks along up, or when the eye is at the target.
        const view_axes axes      = view_axes::looking(target - eye, up);
        const vec3&     forward   = axes.forward;
        const vec3&     right     = axes.right;
        const vec3&     camera_up = axes.up;

        mat4 result;

        result[0, 0] = right.x;
        result[1, 0] = right.y;
        result[2, 0] = right.z;

        result[0, 1] = camera_up.x;
        result[1, 1] = camera_up.y;
        result[2, 1] = camera_up.z;

        result[0, 2] = -forward.x;
        result[1, 2] = -forward.y;
        result[2, 2] = -forward.z;

        result[3, 0] = -vec3::dot(right, eye);
        result[3, 1] = -vec3::dot(camera_up, eye);
        result[3, 2] = vec3::dot(forward, eye);

        return result;
    }

    mat4 mat4::operator*(const mat4& other) const
    {
        mat4 result;

        for (int column = 0; column < 4; ++column)
        {
            for (int row = 0; row < 4; ++row)
            {
                float sum = 0.0f;

                for (int k = 0; k < 4; ++k)
                {
                    sum += (*this)[k, row] * other[column, k];
                }

                result[column, row] = sum;
            }
        }

        return result;
    }

    std::optional<mat4> mat4::inverse() const
    {
        const std::array<float, 16>& m = values;

        // The adjugate: each entry is the cofactor of the matching entry of the transpose. Dividing it by the
        // determinant gives the inverse. Since inverting and transposing can be swapped, this works the same
        // with the values stored by column.
        std::array<float, 16> adjugate { };

        adjugate[0]  =  m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
        adjugate[4]  = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
        adjugate[8]  =  m[4] * m[9]  * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
        adjugate[12] = -m[4] * m[9]  * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];

        adjugate[1]  = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
        adjugate[5]  =  m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
        adjugate[9]  = -m[0] * m[9]  * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
        adjugate[13] =  m[0] * m[9]  * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];

        adjugate[2]  =  m[1] * m[6]  * m[15] - m[1] * m[7]  * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7]  - m[13] * m[3] * m[6];
        adjugate[6]  = -m[0] * m[6]  * m[15] + m[0] * m[7]  * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7]  + m[12] * m[3] * m[6];
        adjugate[10] =  m[0] * m[5]  * m[15] - m[0] * m[7]  * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7]  - m[12] * m[3] * m[5];
        adjugate[14] = -m[0] * m[5]  * m[14] + m[0] * m[6]  * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6]  + m[12] * m[2] * m[5];

        adjugate[3]  = -m[1] * m[6]  * m[11] + m[1] * m[7]  * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9]  * m[2] * m[7]  + m[9]  * m[3] * m[6];
        adjugate[7]  =  m[0] * m[6]  * m[11] - m[0] * m[7]  * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8]  * m[2] * m[7]  - m[8]  * m[3] * m[6];
        adjugate[11] = -m[0] * m[5]  * m[11] + m[0] * m[7]  * m[9]  + m[4] * m[1] * m[11] - m[4] * m[3] * m[9]  - m[8]  * m[1] * m[7]  + m[8]  * m[3] * m[5];
        adjugate[15] =  m[0] * m[5]  * m[10] - m[0] * m[6]  * m[9]  - m[4] * m[1] * m[10] + m[4] * m[2] * m[9]  + m[8]  * m[1] * m[6]  - m[8]  * m[2] * m[5];

        // Expanding along the first row: each value times its cofactor.
        const float determinant = m[0] * adjugate[0] + m[1] * adjugate[4] + m[2] * adjugate[8] + m[3] * adjugate[12];

        // How flat the matrix makes space, from the volume its three axes span against the volume they would
        // span at right angles: 1 when they are at right angles, 0 when they lie in a plane. Unlike the
        // determinant on its own, it doesn't shrink with the object, so a small object still inverts.
        const vec3  x_axis { m[0], m[1], m[2] };
        const vec3  y_axis { m[4], m[5], m[6] };
        const vec3  z_axis { m[8], m[9], m[10] };
        const float right_angled_volume = x_axis.length() * y_axis.length() * z_axis.length();
        const float volume              = vec3::dot(x_axis, vec3::cross(y_axis, z_axis));

        if (!(right_angled_volume > 0.0f) || std::abs(volume) <= MINIMUM_FLATNESS * right_angled_volume)
        {
            return std::nullopt;
        }

        mat4 result;

        for (std::size_t index = 0; index < 16; ++index)
        {
            result.values[index] = adjugate[index] / determinant;

            if (!std::isfinite(result.values[index]))
            {
                return std::nullopt;
            }
        }

        return result;
    }

    mat4 mat4::transpose() const
    {
        mat4 result;

        for (int column = 0; column < 4; ++column)
        {
            for (int row = 0; row < 4; ++row)
            {
                result[column, row] = (*this)[row, column];
            }
        }

        return result;
    }

    mat4 mat4::normal_matrix() const
    {
        // The inverse transpose of a 3x3 with columns a, b and c has the columns b x c, c x a and a x b, divided by
        // the determinant. Only the determinant's sign is kept, so a mirroring matrix still turns normals outwards.
        const vec3 a { (*this)[0, 0], (*this)[0, 1], (*this)[0, 2] };
        const vec3 b { (*this)[1, 0], (*this)[1, 1], (*this)[1, 2] };
        const vec3 c { (*this)[2, 0], (*this)[2, 1], (*this)[2, 2] };

        const float sign = vec3::dot(a, vec3::cross(b, c)) < 0.0f ? -1.0f : 1.0f;

        const std::array columns { vec3::cross(b, c) * sign, vec3::cross(c, a) * sign, vec3::cross(a, b) * sign };

        mat4 result;

        for (int column = 0; column < 3; ++column)
        {
            result[column, 0] = columns[static_cast<std::size_t>(column)].x;
            result[column, 1] = columns[static_cast<std::size_t>(column)].y;
            result[column, 2] = columns[static_cast<std::size_t>(column)].z;
        }

        return result;
    }

    vec3 mat4::transform_point(const vec3& point) const
    {
        // The point is (x, y, z, 1), so the last column moves it.
        return
        {
            (*this)[0, 0] * point.x + (*this)[1, 0] * point.y + (*this)[2, 0] * point.z + (*this)[3, 0],
            (*this)[0, 1] * point.x + (*this)[1, 1] * point.y + (*this)[2, 1] * point.z + (*this)[3, 1],
            (*this)[0, 2] * point.x + (*this)[1, 2] * point.y + (*this)[2, 2] * point.z + (*this)[3, 2]
        };
    }

    vec3 mat4::transform_direction(const vec3& direction) const
    {
        // The direction is (x, y, z, 0), so the last column has no effect.
        return
        {
            (*this)[0, 0] * direction.x + (*this)[1, 0] * direction.y + (*this)[2, 0] * direction.z,
            (*this)[0, 1] * direction.x + (*this)[1, 1] * direction.y + (*this)[2, 1] * direction.z,
            (*this)[0, 2] * direction.x + (*this)[1, 2] * direction.y + (*this)[2, 2] * direction.z
        };
    }

    float mat4::operator[](const int column, const int row) const
    {
        return values[column * 4 + row];
    }

    float& mat4::operator[](const int column, const int row)
    {
        return values[column * 4 + row];
    }
}
