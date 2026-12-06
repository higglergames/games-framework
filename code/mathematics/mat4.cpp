#include "mat4.hpp"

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

    mat4 mat4::look_at(const vec3& eye, const vec3& target, const vec3& up)
    {
        const vec3 forward   = (target - eye).normalized();
        const vec3 right     = vec3::cross(forward, up).normalized();
        const vec3 camera_up = vec3::cross(right, forward);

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

    float mat4::operator[](const int column, const int row) const
    {
        return values[column * 4 + row];
    }

    float& mat4::operator[](const int column, const int row)
    {
        return values[column * 4 + row];
    }
}
