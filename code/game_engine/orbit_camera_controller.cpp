#include "orbit_camera_controller.hpp"

#include "math/constants.hpp"
#include "math/directions.hpp"
#include "math/functions.hpp"

#include "mathematics/view_axes.hpp"

// Keeps the camera just short of straight above or below the target, where the view would flip.
constexpr auto MAXIMUM_PITCH = math::pi / 2.0f - 0.01f;

OrbitCameraController::OrbitCameraController(const Camera& camera, const settings& settings)
    : m_settings(settings)
    , m_target(camera.target())
{
    const auto offset = camera.position() - m_target;

    m_distance = std::clamp(offset.length(), m_settings.minimum_distance, m_settings.maximum_distance);
    m_yaw      = std::atan2(offset.x, offset.z);

    // The angle above the ground, as asin(y / length) but without dividing: a camera that starts at its target
    // gets a level view instead of NaN, which clamp would pass on to every later position.
    m_pitch = std::clamp(std::atan2(offset.y, std::hypot(offset.x, offset.z)), -MAXIMUM_PITCH, MAXIMUM_PITCH);
}

void OrbitCameraController::update(const platform::WindowInput& input, Camera& camera, const bool mouse_over_interface)
{
    const auto delta_x = static_cast<float>(input.mouse_delta_x());
    const auto delta_y = static_cast<float>(input.mouse_delta_y());

    if (!input.is_mouse_button_down(platform::MouseButton::Middle))
    {
        m_dragging = false;
    }
    else if (input.was_mouse_button_pressed(platform::MouseButton::Middle) && !mouse_over_interface)
    {
        m_dragging = true;
    }

    if (m_dragging)
    {
        if (input.is_key_down(platform::Key::Shift))
        {
            // The scene follows the mouse, so the target moves the other way along the camera's right axis.
            // The screen's y grows downwards, so moving the mouse down moves the target up. The axes come from
            // this controller's own view, which the camera only gets at the end of the update.
            const auto [forward, right, up] = math::view_axes::looking(offset() * -1.0f, math::directions::up);

            const auto pan_scale = m_settings.pan_speed * m_distance;

            m_target += right * (-delta_x * pan_scale) + up * (delta_y * pan_scale);
        }
        else
        {
            // Dragging right turns the scene to the right, and dragging down raises the camera to look from above.
            m_yaw   -= delta_x * m_settings.orbit_speed;
            m_pitch  = std::clamp(m_pitch + delta_y * m_settings.orbit_speed, -MAXIMUM_PITCH, MAXIMUM_PITCH);
        }
    }

    if (input.wheel_delta() != 0.0f && !mouse_over_interface)
    {
        m_distance = std::clamp(m_distance * std::pow(m_settings.zoom_step, input.wheel_delta()), m_settings.minimum_distance, m_settings.maximum_distance);
    }

    camera.set_target(m_target);
    camera.set_position(m_target + offset());
}

core::vec3 OrbitCameraController::offset() const
{
    const auto horizontal = m_distance * math::cos(m_pitch);

    return
    {
        .x = horizontal * math::sin(m_yaw),
        .y = m_distance * math::sin(m_pitch),
        .z = horizontal * math::cos(m_yaw)
    };
}
