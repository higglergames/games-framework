#include "camera.hpp"

#include <numbers>

namespace
{
    constexpr Vector3 WORLD_UP { 0.0f, 1.0f, 0.0f };
}

Camera::Camera(const Settings& settings)
    : m_settings(settings)
{
}

void Camera::set_position(const Vector3& position)
{
    m_settings.position = position;
}

void Camera::set_target(const Vector3& target)
{
    m_settings.target = target;
}

void Camera::set_aspect_ratio(float aspect_ratio)
{
    m_settings.aspect_ratio = aspect_ratio;
}

Matrix4 Camera::view() const
{
    return Matrix4::look_at(m_settings.position, m_settings.target, WORLD_UP);
}

Matrix4 Camera::projection() const
{
    const float field_of_view = m_settings.field_of_view_degrees * std::numbers::pi_v<float> / 180.0f;

    return Matrix4::perspective(field_of_view, m_settings.aspect_ratio, m_settings.near_plane, m_settings.far_plane);
}
