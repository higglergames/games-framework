#include "window_input.hpp"

namespace platform
{
    bool WindowInput::is_key_down(Key key) const
    {
        return m_keys_down[static_cast<std::uint8_t>(key)];
    }

    bool WindowInput::is_mouse_button_down(const MouseButton button) const
    {
        return m_mouse_buttons_down[static_cast<std::size_t>(button)];
    }

    bool WindowInput::was_mouse_button_pressed(const MouseButton button) const
    {
        return m_mouse_buttons_pressed[static_cast<std::size_t>(button)];
    }

    bool WindowInput::has_mouse_position() const
    {
        return m_has_mouse_position;
    }

    int WindowInput::mouse_x() const
    {
        return m_mouse_x;
    }

    int WindowInput::mouse_y() const
    {
        return m_mouse_y;
    }

    int WindowInput::mouse_delta_x() const
    {
        return m_mouse_delta_x;
    }

    int WindowInput::mouse_delta_y() const
    {
        return m_mouse_delta_y;
    }

    float WindowInput::wheel_delta() const
    {
        return m_wheel_delta;
    }

    void WindowInput::set_key_down(WPARAM virtual_key, bool down)
    {
        if (virtual_key < m_keys_down.size())
        {
            m_keys_down[virtual_key] = down;
        }
    }

    void WindowInput::set_mouse_button_down(const MouseButton button, const bool down)
    {
        const auto index = static_cast<std::size_t>(button);

        if (down && !m_mouse_buttons_down[index])
        {
            m_mouse_buttons_pressed[index] = true;
        }

        m_mouse_buttons_down[index] = down;
    }

    void WindowInput::move_mouse_to(const int x, const int y)
    {
        if (m_has_mouse_position)
        {
            m_mouse_delta_x += x - m_mouse_x;
            m_mouse_delta_y += y - m_mouse_y;
        }

        m_mouse_x            = x;
        m_mouse_y            = y;
        m_has_mouse_position = true;
    }

    void WindowInput::turn_wheel(const float notches)
    {
        m_wheel_delta += notches;
    }

    void WindowInput::begin_frame()
    {
        m_mouse_delta_x = 0;
        m_mouse_delta_y = 0;
        m_wheel_delta   = 0.0f;

        m_mouse_buttons_pressed.fill(false);
    }

    void WindowInput::release_all()
    {
        m_keys_down.fill(false);
        m_mouse_buttons_down.fill(false);
    }

    bool WindowInput::any_mouse_button_down() const
    {
        return std::ranges::any_of(m_mouse_buttons_down, [](const bool down) { return down; });
    }
}
