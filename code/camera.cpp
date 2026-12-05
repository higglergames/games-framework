#include "camera.hpp"

#include "angles.hpp"

namespace
{
    constexpr vec3 WORLD_UP { 0.0f, 1.0f, 0.0f };
}

Camera::Camera(const settings& settings)
    : m_settings(settings)
{
}

void Camera::set_position(const vec3& position)
{
    m_settings.position = position;
}

void Camera::set_target(const vec3& target)
{
    m_settings.target = target;
}

void Camera::set_aspect_ratio(float aspect_ratio)
{
    m_settings.aspect_ratio = aspect_ratio;
}

mat4 Camera::view() const
{
    return mat4::look_at(m_settings.position, m_settings.target, WORLD_UP);
}

mat4 Camera::projection() const
{
    const float field_of_view = degrees_to_radians(m_settings.field_of_view_degrees);

    return mat4::perspective(field_of_view, m_settings.aspect_ratio, m_settings.near_plane, m_settings.far_plane);
}
