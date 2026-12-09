#pragma once

#include "window.hpp"
#include "window_input.hpp"

namespace platform
{
    // Receives and handles the messages for a window, and passes keyboard and mouse messages to its input.
    // It takes over the window's procedure while it exists, so it must be destroyed before the window.
    class WindowEvents
    {
    public:
        WindowEvents(const Window& window, WindowInput& input);
        ~WindowEvents();

        // The window sends its messages to this object's address, so a copy would never receive them.
        WindowEvents(const WindowEvents&)            = delete;
        WindowEvents& operator=(const WindowEvents&) = delete;

        // Handles every pending message. Returns false once the window has been asked to close.
        [[nodiscard]] bool process();

        void request_close();

        // True if the window's drawing area changed size since the process() before the last one: during the last
        // one, or between them.
        [[nodiscard]] bool was_resized() const;

        // The size of the window's drawing area. Minimizing doesn't change it, so it is never zero.
        [[nodiscard]] int  width() const;
        [[nodiscard]] int height() const;

    private:
        static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param);

        LRESULT handle_message(UINT message, WPARAM w_param, LPARAM l_param);

        void press_mouse_button(MouseButton button);
        void release_mouse_button(MouseButton button);

        HWND         m_window          { };
        WindowInput& m_input;
        bool         m_close_requested { };
        bool         m_resized         { };
        int          m_width           { };
        int          m_height          { };

        // The size when was_resized() was last worked out.
        int m_reported_width  { };
        int m_reported_height { };
    };
}
