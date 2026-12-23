#include "window_input.hpp"

namespace platform
{
    bool WindowInput::is_key_down(const Key key) const
    {
        return m_keys_down[std::to_underlying(key)];
    }

    bool WindowInput::was_key_pressed(const Key key) const
    {
        return m_keys_pressed[std::to_underlying(key)];
    }

    std::span<const keystroke> WindowInput::keystrokes() const
    {
        return m_keystrokes;
    }

    bool WindowInput::is_mouse_button_down(const MouseButton button) const
    {
        return m_mouse_buttons_down[std::to_underlying(button)];
    }

    bool WindowInput::was_mouse_button_pressed(const MouseButton button) const
    {
        return m_mouse_buttons_pressed[std::to_underlying(button)];
    }

    bool WindowInput::was_focus_lost() const
    {
        return m_focus_lost;
    }

    bool WindowInput::were_mouse_buttons_cancelled() const
    {
        return m_mouse_buttons_cancelled;
    }

    bool WindowInput::has_mouse_position() const
    {
        return m_has_mouse_position;
    }

    float WindowInput::display_scale() const
    {
        return m_display_scale;
    }

    float WindowInput::interface_scale() const
    {
        return m_interface_scale;
    }

    void WindowInput::set_display_scale(const float scale)
    {
        m_display_scale = scale;
    }

    void WindowInput::set_interface_scale(const float scale)
    {
        m_interface_scale = scale;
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

    void WindowInput::set_key_down(const WPARAM virtual_key, const bool down)
    {
        if (virtual_key >= m_keys_down.size())
        {
            return;
        }

        if (down)
        {
            // A key already down is repeating.
            m_keys_pressed[virtual_key] = m_keys_pressed[virtual_key] || !m_keys_down[virtual_key];

            m_keystrokes.emplace_back(static_cast<Key>(virtual_key));
        }

        m_keys_down[virtual_key] = down;
    }

    void WindowInput::type_utf16(const wchar_t unit)
    {
        constexpr wchar_t  FIRST_HIGH_SURROGATE = 0xD800;
        constexpr wchar_t  FIRST_LOW_SURROGATE  = 0xDC00;
        constexpr wchar_t  LAST_LOW_SURROGATE   = 0xDFFF;
        constexpr char32_t FIRST_PRINTABLE      = 0x20;
        constexpr char32_t DELETE_CHARACTER     = 0x7F;
        constexpr char32_t FIRST_SUPPLEMENTARY  = 0x10000;

        if (unit >= FIRST_HIGH_SURROGATE && unit < FIRST_LOW_SURROGATE)
        {
            m_high_surrogate = unit;
            return;
        }

        char32_t character = unit;

        if (unit >= FIRST_LOW_SURROGATE && unit <= LAST_LOW_SURROGATE)
        {
            // A second half without a first half is dropped.
            if (m_high_surrogate == 0)
            {
                return;
            }

            character = FIRST_SUPPLEMENTARY + ((static_cast<char32_t>(m_high_surrogate) - FIRST_HIGH_SURROGATE) << 10) + (static_cast<char32_t>(unit) - FIRST_LOW_SURROGATE);
        }

        m_high_surrogate = 0;

        if (character >= FIRST_PRINTABLE && character != DELETE_CHARACTER)
        {
            m_keystrokes.emplace_back(character);
        }
    }

    void WindowInput::set_mouse_button_down(const MouseButton button, const bool down)
    {
        const auto index = std::to_underlying(button);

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

    void WindowInput::forget_mouse_position()
    {
        m_has_mouse_position = false;
    }

    void WindowInput::turn_wheel(const float notches)
    {
        m_wheel_delta += notches;
    }

    void WindowInput::consume_key_press(const Key key)
    {
        m_keys_pressed[std::to_underlying(key)] = false;

        std::erase(m_keystrokes, keystroke { key });
    }

    void WindowInput::begin_frame()
    {
        m_mouse_delta_x = 0;
        m_mouse_delta_y = 0;
        m_wheel_delta   = 0.0f;
        m_focus_lost    = false;

        m_mouse_buttons_cancelled = false;

        m_mouse_buttons_pressed.fill(false);
        m_keys_pressed.fill(false);
        m_keystrokes.clear();
    }

    void WindowInput::release_all()
    {
        m_keys_down.fill(false);
        cancel_mouse_buttons();
        forget_mouse_position();

        m_focus_lost = true;
    }

    void WindowInput::cancel_mouse_buttons()
    {
        m_mouse_buttons_down.fill(false);

        // A press earlier in the frame is let go with them, so a control doesn't take it for a press and the
        // button being up for its release, which would click it. A press after this, in the same frame, still
        // counts.
        m_mouse_buttons_pressed.fill(false);

        m_mouse_buttons_cancelled = true;
    }

    bool WindowInput::any_mouse_button_down() const
    {
        return std::ranges::any_of(m_mouse_buttons_down, [](const bool down) { return down; });
    }
}
