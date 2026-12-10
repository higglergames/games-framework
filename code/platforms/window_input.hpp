#pragma once

#include <windows.h>

namespace platform
{
    // Keys use their Win32 virtual key codes as values. Letter keys' codes are their capital letters.
    enum class Key : std::uint8_t
    {
        Backspace = VK_BACK,
        Enter     = VK_RETURN,
        Shift     = VK_SHIFT,
        Control   = VK_CONTROL,
        Escape    = VK_ESCAPE,
        Alt       = VK_MENU,
        End       = VK_END,
        Home      = VK_HOME,
        Left      = VK_LEFT,
        Right     = VK_RIGHT,
        Delete    = VK_DELETE,
        F11       = VK_F11,
        E         = 'E',
        K         = 'K',
        W         = 'W'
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

        // True if the key went down during the last WindowEvents::process(), not counting the repeats of a key
        // held down. For actions done once per press, such as closing the window.
        [[nodiscard]] bool was_key_pressed(Key key) const;

        // True if the key went down during the last WindowEvents::process(), or repeated because it is held down,
        // as often as the user's keyboard repeat setting says. For keys that edit text, such as Backspace.
        [[nodiscard]] bool was_key_typed(Key key) const;

        // The characters typed during the last WindowEvents::process(), in order, after the keyboard layout,
        // Shift and dead keys made them, such as "é" from ' then e. Control characters, which keys such as
        // Backspace, Enter and Tab also type, are left out: check those keys instead.
        [[nodiscard]] std::u32string_view typed_text() const;

        // True if the button went down during the last WindowEvents::process().
        [[nodiscard]] bool was_mouse_button_pressed(MouseButton button) const;

        // True if the window lost focus during the last WindowEvents::process(). The keys and buttons that were
        // down then are released without the user letting go of them, so that release isn't a click.
        [[nodiscard]] bool was_focus_lost() const;

        // True if the mouse buttons were released during the last WindowEvents::process() without the user
        // letting go of them, because the window lost focus or another window took the mouse capture, so that
        // release isn't a click.
        [[nodiscard]] bool were_mouse_buttons_cancelled() const;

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

        // Called again for each repeat while the key is held down.
        void set_key_down(WPARAM virtual_key, bool down);

        // Adds a character from a WM_CHAR message, which comes in UTF-16: characters beyond U+FFFF come as two
        // messages, a high surrogate and then a low one.
        void type_utf16(wchar_t unit);
        void set_mouse_button_down(MouseButton button, bool down);

        // The mouse's position inside the window's drawing area, in pixels from the top left corner.
        void move_mouse_to(int x, int y);

        void turn_wheel(float notches);

        // Clears the mouse movement, wheel turns, button and key presses and typed text, so they only cover one
        // WindowEvents::process().
        void begin_frame();

        // Releases every key and mouse button, for when the window loses focus and stops receiving the messages
        // that release them. was_focus_lost() and were_mouse_buttons_cancelled() then say so until the next frame.
        void release_all();

        // Releases the mouse buttons, for when another window takes the mouse capture and so gets the button-up
        // messages. were_mouse_buttons_cancelled() then says so until the next frame.
        void cancel_mouse_buttons();

        [[nodiscard]] bool any_mouse_button_down() const;

        // Takes back this frame's press of the key, and its repeats, for a shortcut that used it: was_key_pressed()
        // and was_key_typed() say false for it until the next frame, so nothing checked later, such as a text
        // field, also acts on it. The key stays down.
        void consume_key_press(Key key);

    private:
        std::array<bool, 256> m_keys_down             { };
        std::array<bool, 256> m_keys_pressed          { };
        std::array<bool, 256> m_keys_typed            { };
        std::array<bool, 3>   m_mouse_buttons_down    { };
        std::array<bool, 3>   m_mouse_buttons_pressed { };

        // The last mouse position, so the next one can be turned into movement.
        int  m_mouse_x            { };
        int  m_mouse_y            { };
        bool m_has_mouse_position { };

        int   m_mouse_delta_x { };
        int   m_mouse_delta_y { };
        float m_wheel_delta   { };

        bool m_focus_lost              { };
        bool m_mouse_buttons_cancelled { };

        std::u32string m_typed_text;

        // The first half of a character beyond U+FFFF, waiting for its second half.
        wchar_t m_high_surrogate { };
    };
}
