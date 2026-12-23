#pragma once

namespace platform
{
    // Keys use their Win32 virtual key codes as values. Letter keys' codes are their capital letters, and digit
    // keys' codes their digits.
    enum class Key : std::uint8_t
    {
        Backspace = VK_BACK,
        Tab       = VK_TAB,
        Enter     = VK_RETURN,
        Shift     = VK_SHIFT,
        Control   = VK_CONTROL,
        Escape    = VK_ESCAPE,
        Alt       = VK_MENU,
        Space     = VK_SPACE,
        End       = VK_END,
        Home      = VK_HOME,
        Left      = VK_LEFT,
        Up        = VK_UP,
        Right     = VK_RIGHT,
        Down      = VK_DOWN,
        Delete    = VK_DELETE,

        // F10 opens a window's menu in Windows, and F12 breaks into an attached debugger, so they are left out.
        F5        = VK_F5,
        F6        = VK_F6,
        F7        = VK_F7,
        F8        = VK_F8,
        F9        = VK_F9,
        F11       = VK_F11,

        // The letter keys.
        A         = 'A',
        B         = 'B',
        C         = 'C',
        D         = 'D',
        E         = 'E',
        F         = 'F',
        G         = 'G',
        H         = 'H',
        I         = 'I',
        J         = 'J',
        K         = 'K',
        L         = 'L',
        M         = 'M',
        N         = 'N',
        O         = 'O',
        P         = 'P',
        Q         = 'Q',
        R         = 'R',
        S         = 'S',
        T         = 'T',
        U         = 'U',
        V         = 'V',
        W         = 'W',
        X         = 'X',
        Y         = 'Y',
        Z         = 'Z',

        // The digit keys above the letters.
        Digit0    = '0',
        Digit1    = '1',
        Digit2    = '2',
        Digit3    = '3',
        Digit4    = '4',
        Digit5    = '5',
        Digit6    = '6',
        Digit7    = '7',
        Digit8    = '8',
        Digit9    = '9',

        // The digit keys on the keypad, which type digits while Num Lock is on.
        Numpad0   = VK_NUMPAD0,
        Numpad1   = VK_NUMPAD1,
        Numpad2   = VK_NUMPAD2,
        Numpad3   = VK_NUMPAD3,
        Numpad4   = VK_NUMPAD4,
        Numpad5   = VK_NUMPAD5,
        Numpad6   = VK_NUMPAD6,
        Numpad7   = VK_NUMPAD7,
        Numpad8   = VK_NUMPAD8,
        Numpad9   = VK_NUMPAD9
    };

    // The digit key above the letters for a digit from 0 to 9, such as Key::Digit1 for 1.
    [[nodiscard]] constexpr Key digit_key(const int digit)
    {
        if (digit < 0 || digit > 9)
        {
            throw std::out_of_range(std::format("{} isn't a digit from 0 to 9", digit));
        }

        return static_cast<Key>(std::to_underlying(Key::Digit0) + digit);
    }

    // The keypad's digit key for a digit from 0 to 9, such as Key::Numpad1 for 1.
    [[nodiscard]] constexpr Key numpad_key(const int digit)
    {
        if (digit < 0 || digit > 9)
        {
            throw std::out_of_range(std::format("{} isn't a digit from 0 to 9", digit));
        }

        return static_cast<Key>(std::to_underlying(Key::Numpad0) + digit);
    }

    // digit_key() and numpad_key() count from 0, so the codes must follow each other.
    static_assert(std::to_underlying(Key::Digit9)  - std::to_underlying(Key::Digit0)  == 9);
    static_assert(std::to_underlying(Key::Numpad9) - std::to_underlying(Key::Numpad0) == 9);
    static_assert(digit_key(7) == Key::Digit7 && numpad_key(7) == Key::Numpad7);

    enum class MouseButton : std::uint8_t
    {
        Left,
        Right,
        Middle
    };

    // One thing typed: a character, after the keyboard layout, Shift and dead keys made it, such as "é" from '
    // then e, or a key going down or repeating because it is held down, such as Backspace.
    using keystroke = std::variant<char32_t, Key>;

    // Holds the keyboard and mouse state of a window. WindowEvents updates it from the window's messages.
    class WindowInput
    {
    public:
        [[nodiscard]] bool is_key_down(Key key) const;
        [[nodiscard]] bool is_mouse_button_down(MouseButton button) const;

        // True if the key went down during the last WindowEvents::process(), not counting the repeats of a key
        // held down. For actions done once per press, such as closing the window.
        [[nodiscard]] bool was_key_pressed(Key key) const;

        // Everything typed during the last WindowEvents::process(), in the order it was typed, for editing text:
        // each character, and each key going down or repeating, as often as the user's keyboard repeat setting
        // says. A key comes before the character it types. Control characters, which keys such as Backspace,
        // Enter and Tab also type, are left out: their keys are there instead.
        [[nodiscard]] std::span<const keystroke> keystrokes() const;

        // True if the button went down during the last WindowEvents::process(), and wasn't released by a cancel
        // after it there, such as the window losing focus.
        [[nodiscard]] bool was_mouse_button_pressed(MouseButton button) const;

        // True if the window lost focus during the last WindowEvents::process(). The keys and buttons that were
        // down then are released without the user letting go of them, so that release isn't a click.
        [[nodiscard]] bool was_focus_lost() const;

        // True if the mouse buttons were released during the last WindowEvents::process() without the user
        // letting go of them, because the window lost focus or another window took the mouse capture, so that
        // release isn't a click.
        [[nodiscard]] bool were_mouse_buttons_cancelled() const;

        // False until the mouse moves over the window, and again once it leaves the window or the window loses
        // focus, until it moves over it again. While a button is held, as for a drag, the mouse is followed
        // outside the window too, until the button is let go.
        [[nodiscard]] bool has_mouse_position() const;

        // The mouse's position inside the window's drawing area, in pixels from the top left corner.
        [[nodiscard]] int mouse_x() const;
        [[nodiscard]] int mouse_y() const;

        // The scale the display is set to, such as 1 at 100% and 1.5 at 150%. It changes when the window moves to a
        // display with another scale.
        [[nodiscard]] float display_scale() const;

        // How many of the window's pixels make one pixel of the interface: the display scale, so the interface keeps
        // the same size on screen at any of them, or less in a window smaller than the interface's design size (see
        // WindowManager::settings), so all of it still fits. Give this one to the fonts and to the sprite and text
        // renderers, as the controls find the mouse with it.
        [[nodiscard]] float interface_scale() const;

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

        // Forgets where the mouse is, for when it leaves the window, so nothing stays hovered.
        void forget_mouse_position();

        void turn_wheel(float notches);

        void set_display_scale(float scale);
        void set_interface_scale(float scale);

        // Clears the mouse movement, wheel turns, button and key presses and keystrokes, so they only cover one
        // WindowEvents::process().
        void begin_frame();

        // Releases every key and mouse button, and forgets where the mouse is, for when the window loses focus and
        // stops receiving the messages that release them. was_focus_lost() and were_mouse_buttons_cancelled() then
        // say so until the next frame.
        void release_all();

        // Releases the mouse buttons, and forgets the presses so far this frame, for when another window takes
        // the mouse capture and so gets the button-up messages. were_mouse_buttons_cancelled() then says so until
        // the next frame.
        void cancel_mouse_buttons();

        [[nodiscard]] bool any_mouse_button_down() const;

        // Takes back this frame's press of the key, and its repeats, for a shortcut that used it: was_key_pressed()
        // says false for it until the next frame, and keystrokes() leaves it out, so nothing checked later, such
        // as a text field, also acts on it. The key stays down.
        void consume_key_press(Key key);

    private:
        std::array<bool, 256> m_keys_down             { };
        std::array<bool, 256> m_keys_pressed          { };
        std::array<bool, 3>   m_mouse_buttons_down    { };
        std::array<bool, 3>   m_mouse_buttons_pressed { };

        // The last mouse position, so the next one can be turned into movement.
        int  m_mouse_x            { };
        int  m_mouse_y            { };
        bool m_has_mouse_position { };

        float m_display_scale   { 1.0f };
        float m_interface_scale { 1.0f };

        int   m_mouse_delta_x { };
        int   m_mouse_delta_y { };
        float m_wheel_delta   { };

        bool m_focus_lost              { };
        bool m_mouse_buttons_cancelled { };

        std::vector<keystroke> m_keystrokes;

        // The first half of a character beyond U+FFFF, waiting for its second half.
        wchar_t m_high_surrogate { };
    };
}
