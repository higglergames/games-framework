#pragma once

#include <windows.h>

namespace platform
{
    // Keys use their Win32 virtual key codes as values. Letter keys' codes are their capital letters.
    enum class Key : std::uint8_t
    {
        Escape = VK_ESCAPE,
        Shift  = VK_SHIFT,
        E      = 'E',
        W      = 'W'
    };

    enum class MouseButton : std::uint8_t
    {
        Left,
        Right,
        Middle
    };

    // Holds the keyboard and mouse state of a window. WindowEvents updates it from the window's messages.
    class WindowInput
    {
    public:
        [[nodiscard]] bool is_key_down(Key key) const;
        [[nodiscard]] bool is_mouse_button_down(MouseButton button) const;

        // True if the button went down during the last WindowEvents::process().
        [[nodiscard]] bool was_mouse_button_pressed(MouseButton button) const;

        // False until the mouse first moves over the window.
        [[nodiscard]] bool has_mouse_position() const;

        // The mouse's position inside the window's drawing area, in pixels from the top left corner.
        [[nodiscard]] int mouse_x() const;
        [[nodiscard]] int mouse_y() const;

        // How far the mouse moved during the last WindowEvents::process(), in pixels. y grows downwards.
        [[nodiscard]] int mouse_delta_x() const;
        [[nodiscard]] int mouse_delta_y() const;

        // How many notches the mouse wheel turned during the last WindowEvents::process(). Positive is away from
        // the user. Can be a fraction on mice and touchpads that scroll smoothly.
        [[nodiscard]] float wheel_delta() const;

        void set_key_down(WPARAM virtual_key, bool down);
        void set_mouse_button_down(MouseButton button, bool down);

        // The mouse's position inside the window's drawing area, in pixels from the top left corner.
        void move_mouse_to(int x, int y);

        void turn_wheel(float notches);

        // Clears the mouse movement, wheel turns and button presses, so they only cover one
        // WindowEvents::process().
        void begin_frame();

        // Releases every key and mouse button, for when the window loses focus and stops receiving the messages
        // that release them.
        void release_all();

        [[nodiscard]] bool any_mouse_button_down() const;

    private:
        std::array<bool, 256> m_keys_down             { };
        std::array<bool, 3>   m_mouse_buttons_down    { };
        std::array<bool, 3>   m_mouse_buttons_pressed { };

        // The last mouse position, so the next one can be turned into movement.
        int  m_mouse_x            { };
        int  m_mouse_y            { };
        bool m_has_mouse_position { };

        int   m_mouse_delta_x { };
        int   m_mouse_delta_y { };
        float m_wheel_delta   { };
    };
}
