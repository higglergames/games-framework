#pragma once

#include "message_waiter.hpp"
#include "window.hpp"
#include "window_input.hpp"

#include "core/base/window_events.hpp"

namespace platform
{
    // Receives and handles the messages for a window, and passes keyboard and mouse messages to its input.
    // It takes over the window's procedure while it exists, so it must be destroyed before the window. A fullscreen
    // window is fitted to its monitor again when the display changes.
    class WindowEvents final : public core::base::WindowEvents
    {
    public:
        // design_width and design_height are the smallest size the interface fits in, in interface pixels, as in
        // WindowManager::settings. Throws if one is below 0.
        WindowEvents(const Window& window, WindowInput& input, int design_width, int design_height);
        ~WindowEvents();

        // The window sends its messages to this object's address, so a copy would never receive them.
        WindowEvents(const WindowEvents&)            = delete;
        WindowEvents& operator=(const WindowEvents&) = delete;

        // Handles every pending message. Returns false once the window has been asked to close. When the window has
        // been minimized, this returns once, so the app can see that it isn't active and go silent. From the next
        // call on it waits for messages until the window is shown again or asked to close, rather than letting the
        // app draw frames no one sees. While another app's window is active, this one still shows, so this only
        // waits, handling messages as they come, until background_frame_time has passed since it last returned,
        // unless the window becomes active or is asked to close first.
        [[nodiscard]] bool process(std::chrono::steady_clock::duration background_frame_time);

        void request_close();

        // While the title bar is dragged or the window's edge is, Windows runs its own loop for it, and process()
        // doesn't return until the mouse button is let go. Meanwhile, frame is called about 64 times a second to
        // draw a frame, with the input since the frame before, so the app keeps moving and the window's new area
        // is drawn. frame must not call process(). If frame throws, the drag ends and process() throws it. An
        // empty frame turns this off.
        void set_frame_while_moving(std::function<void()> frame);

        // Whether the window is the one the user is working in: false after Alt+Tab or a click on another app's
        // window, until it is chosen again, and while it is minimized.
        [[nodiscard]] bool active() const;

        // The size of the window's drawing area. Minimizing doesn't change it, so it is never zero.
        [[nodiscard]] int  width() const;
        [[nodiscard]] int height() const;

    private:
        // The display scale for a DPI: 96 DPI is 100%.
        [[nodiscard]] static float display_scale(UINT dpi);

        // Works out the interface's scale from the display scale and the window's size, for when either changes.
        void fit_interface();

        static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param);

        LRESULT handle_message(UINT message, WPARAM w_param, LPARAM l_param);

        // Handles the messages waiting now, without waiting for more.
        void dispatch_messages();

        // Handles messages as they come until the time, or until the window becomes active or is asked to close.
        void wait_while_inactive(std::chrono::steady_clock::time_point until);

        // Calls the frame set for while the window is moved or resized, keeping what it throws for process().
        void draw_frame_while_moving();

        void press_mouse_button(MouseButton button);
        void release_mouse_button(MouseButton button);

        // Asks Windows for a WM_MOUSELEAVE when the mouse leaves the window, unless it is asked already.
        void track_mouse_leaving();

        const Window& m_window;
        HWND          m_handle          { };
        WindowInput&  m_input;
        bool          m_close_requested { };
        bool          m_active          { };
        int           m_width           { };
        int           m_height          { };
        int           m_design_width    { };
        int           m_design_height   { };

        // Whether a WM_MOUSELEAVE is asked for. Windows forgets the request once it sends one.
        bool m_tracking_mouse_leave { };

        std::function<void()> m_frame_while_moving;
        std::exception_ptr    m_frame_error;

        // Whether the window was minimized when process() last returned, so the app has had its frame for it.
        bool m_returned_minimized { };

        // When process() last returned, which the next one waits from while the window isn't active.
        std::chrono::steady_clock::time_point m_processed;
        MessageWaiter                         m_waiter;
    };
}
