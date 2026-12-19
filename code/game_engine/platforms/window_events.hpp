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

        // Handles every pending message. Returns false once the window has been asked to close. While the window
        // is minimized, nothing of it shows, so this waits for messages until it is shown again or asked to close,
        // rather than letting the app draw frames no one sees.
        [[nodiscard]] bool process();

        void request_close();

        // The size of the window's drawing area. Minimizing doesn't change it, so it is never zero.
        [[nodiscard]] int  width() const;
        [[nodiscard]] int height() const;

    private:
        // The display scale for a DPI: 96 DPI is 100%.
        [[nodiscard]] static float display_scale(UINT dpi);

        static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param);

        LRESULT handle_message(UINT message, WPARAM w_param, LPARAM l_param);

        // Handles the messages waiting now, without waiting for more.
        void dispatch_messages();

        void press_mouse_button(MouseButton button);
        void release_mouse_button(MouseButton button);

        HWND         m_window          { };
        WindowInput& m_input;
        bool         m_close_requested { };
        int          m_width           { };
        int          m_height          { };
    };
}
