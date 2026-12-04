#include "matrix4.hpp"

#include <cmath>

Matrix4::Matrix4()
{
    at(0, 0) = 1.0f;
    at(1, 1) = 1.0f;
    at(2, 2) = 1.0f;
    at(3, 3) = 1.0f;
}

Matrix4 Matrix4::identity()
{
    return Matrix4 { };
}

Matrix4 Matrix4::rotation_y(float angle)
{
    const float cosine = std::cos(angle);
    const float sine   = std::sin(angle);

    Matrix4 result;

    result.at(0, 0) = cosine;
    result.at(0, 2) = -sine;
    result.at(2, 0) = sine;
    result.at(2, 2) = cosine;

    return result;
}

Matrix4 Matrix4::perspective(float field_of_view, float aspect_ratio, float near_plane, float far_plane)
{
    const float focal_length = 1.0f / std::tan(field_of_view / 2.0f);

    Matrix4 result;

    result.at(0, 0) = focal_length / aspect_ratio;
    result.at(1, 1) = focal_length;
    result.at(2, 2) = (far_plane + near_plane) / (near_plane - far_plane);
    result.at(2, 3) = -1.0f;
    result.at(3, 2) = (2.0f * far_plane * near_plane) / (near_plane - far_plane);
    result.at(3, 3) = 0.0f;

    return result;
}

Matrix4 Matrix4::look_at(const Vector3& eye, const Vector3& target, const Vector3& up)
{
    const Vector3 forward   = (target - eye).normalized();
    const Vector3 right     = Vector3::cross(forward, up).normalized();
    const Vector3 camera_up = Vector3::cross(right, forward);

    Matrix4 result;

    result.at(0, 0) = right.x;
    result.at(1, 0) = right.y;
    result.at(2, 0) = right.z;

    result.at(0, 1) = camera_up.x;
    result.at(1, 1) = camera_up.y;
    result.at(2, 1) = camera_up.z;

    result.at(0, 2) = -forward.x;
    result.at(1, 2) = -forward.y;
    result.at(2, 2) = -forward.z;

    result.at(3, 0) = -Vector3::dot(right, eye);
    result.at(3, 1) = -Vector3::dot(camera_up, eye);
    result.at(3, 2) = Vector3::dot(forward, eye);

    return result;
}

Matrix4 Matrix4::operator*(const Matrix4& other) const
{
    Matrix4 result;

    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            float sum = 0.0f;

            for (int k = 0; k < 4; ++k)
            {
                sum += at(k, row) * other.at(column, k);
            }

            result.at(column, row) = sum;
        }
    }

    return result;
}

float Matrix4::at(int column, int row) const
{
    return m_values[column * 4 + row];
}

float& Matrix4::at(int column, int row)
{
    return m_values[column * 4 + row];
}

const float* Matrix4::data() const
{
    return m_values.data();
}
