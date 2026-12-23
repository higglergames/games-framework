#include "camera.hpp"

#include "math/functions.hpp"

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

void Camera::set_aspect_ratio(const float aspect_ratio)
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

math::view_axes Camera::axes() const
{
    return math::view_axes::looking(m_settings.target - m_settings.position, WORLD_UP);
}

core::vec2 Camera::half_size_at_unit_depth() const
{
    const auto half_height = std::tan(math::radians(m_settings.field_of_view) / 2.0f);

    return { half_height * m_settings.aspect_ratio, half_height };
}

math::mat4 Camera::projection() const
{
    return math::mat4::perspective(math::radians(m_settings.field_of_view), m_settings.aspect_ratio, m_settings.near_plane, m_settings.far_plane);
}

math::ray Camera::ray_through(const float x, const float y) const
{
    // The same axes view() uses: forward towards the target, right and up across the screen.
    const auto [forward, right, up] = axes();

    // One step forward, the screen's edges are half its size from the centre.
    const core::vec2 half_size = half_size_at_unit_depth();

    const math::vec3 direction = forward + right * (x * half_size.x) + up * (y * half_size.y);

    return { .origin = m_settings.position, .direction = direction.normalized() };
}

math::ray Camera::ray_through_pixel(const int x, const int y, const int width, const int height) const
{
    const float across = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
    const float down   = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);

    return ray_through(across * 2.0f - 1.0f, 1.0f - down * 2.0f);
}

std::optional<core::vec2> Camera::screen_point(const math::vec3& point) const
{
    // ray_through turned around: how far the point is forward, and across and up for each step forward.
    const auto [forward, right, up] = axes();

    const math::vec3 offset = point - m_settings.position;
    const float      depth  = math::vec3::dot(offset, forward);

    if (depth <= 0.0f)
    {
        return std::nullopt;
    }

    const core::vec2 half_size = half_size_at_unit_depth();

    return core::vec2 { math::vec3::dot(offset, right) / (depth * half_size.x), math::vec3::dot(offset, up) / (depth * half_size.y) };
}
