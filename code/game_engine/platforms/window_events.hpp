#pragma once

#include "message_waiter.hpp"
#include "window.hpp"
#include "window_input.hpp"

namespace platform
{
    // Receives and handles the messages for a window, and passes keyboard and mouse messages to its input.
    // It takes over the window's procedure while it exists, so it must be destroyed before the window. A fullscreen
    // window is fitted to its monitor again when the display changes.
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
        // rather than letting the app draw frames no one sees. While another app's window is active, this one
        // still shows, so this only waits, handling messages as they come, until background_frame_time has passed
        // since it last returned, unless the window becomes active or is asked to close first.
        [[nodiscard]] bool process(std::chrono::steady_clock::duration background_frame_time);

        void request_close();

        // Whether the window is the one the user is working in: false after Alt+Tab or a click on another app's
        // window, until it is chosen again.
        [[nodiscard]] bool active() const;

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

        // Handles messages as they come until the time, or until the window becomes active or is asked to close.
        void wait_while_inactive(std::chrono::steady_clock::time_point until);

        void press_mouse_button(MouseButton button);
        void release_mouse_button(MouseButton button);

        const Window& m_window;
        HWND          m_handle          { };
        WindowInput&  m_input;
        bool          m_close_requested { };
        bool          m_active          { };
        int           m_width           { };
        int           m_height          { };

        // When process() last returned, which the next one waits from while the window isn't active.
        std::chrono::steady_clock::time_point m_processed;
        MessageWaiter                         m_waiter;
    };
}
