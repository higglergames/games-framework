#include "camera.hpp"

#include "mathematics/angles.hpp"

constexpr math::vec3 WORLD_UP { 0.0f, 1.0f, 0.0f };

Camera::Camera(const settings& settings)
    : m_settings(settings)
{
}

void Camera::set_position(const math::vec3& position)
{
    m_settings.position = position;
}

void Camera::set_target(const math::vec3& target)
{
    m_settings.target = target;
}

void Camera::set_aspect_ratio(float aspect_ratio)
{
    m_settings.aspect_ratio = aspect_ratio;
}

const math::vec3& Camera::position() const
{
    return m_settings.position;
}

const math::vec3& Camera::target() const
{
    return m_settings.target;
}

float Camera::field_of_view() const
{
    return m_settings.field_of_view;
}

math::mat4 Camera::view() const
{
    return math::mat4::look_at(m_settings.position, m_settings.target, WORLD_UP);
}

math::mat4 Camera::projection() const
{
    return math::mat4::perspective(math::degrees_to_radians(m_settings.field_of_view), m_settings.aspect_ratio, m_settings.near_plane, m_settings.far_plane);
}

math::ray Camera::ray_through(const float x, const float y) const
{
    // The same axes view() uses: forward towards the target, right and up across the screen.
    const math::vec3 forward = (m_settings.target - m_settings.position).normalized();
    const math::vec3 right   = math::vec3::cross(forward, WORLD_UP).normalized();
    const math::vec3 up      = math::vec3::cross(right, forward);

    // One step forward, the screen's top edge is half_height above the centre, as projection() sets it, and
    // its right edge is half_height * aspect_ratio to the right.
    const float half_height = std::tan(math::degrees_to_radians(m_settings.field_of_view) / 2.0f);
    const float half_width  = half_height * m_settings.aspect_ratio;

    const math::vec3 direction = forward + right * (x * half_width) + up * (y * half_height);

    return { .origin = m_settings.position, .direction = direction.normalized() };
}

std::optional<math::vec2> Camera::screen_point(const math::vec3& point) const
{
    // ray_through turned around: how far the point is forward, and across and up for each step forward.
    const math::vec3 forward = (m_settings.target - m_settings.position).normalized();
    const math::vec3 right   = math::vec3::cross(forward, WORLD_UP).normalized();
    const math::vec3 up      = math::vec3::cross(right, forward);

    const math::vec3 offset = point - m_settings.position;
    const float      depth  = math::vec3::dot(offset, forward);

    if (depth <= 0.0f)
    {
        return std::nullopt;
    }

    const float half_height = std::tan(math::degrees_to_radians(m_settings.field_of_view) / 2.0f);
    const float half_width  = half_height * m_settings.aspect_ratio;

    return math::vec2 { math::vec3::dot(offset, right) / (depth * half_width), math::vec3::dot(offset, up) / (depth * half_height) };
}
