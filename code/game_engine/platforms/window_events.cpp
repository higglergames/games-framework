#include "window_events.hpp"

namespace platform
{
    namespace
    {
        // The timer that draws frames while the window is moved or resized. Windows fires timers no more often
        // than its clock ticks, about 64 times a second, so asking for its shortest gives that.
        constexpr UINT_PTR MOVING_TIMER = 1;

        // The interface shrinks in steps of a sixteenth, as the fonts are made again for each scale: resizing the
        // window would otherwise make them again, and keep another file of them, for every pixel it moves.
        constexpr float FIT_STEPS = 16.0f;

        // The smallest it shrinks to. Text is long unreadable there, so in a smaller window it is cut off.
        constexpr float SMALLEST_FIT = 0.25f;
    }

    WindowEvents::WindowEvents(const Window& window, WindowInput& input, const int design_width, const int design_height)
        : m_window(window)
        , m_handle(window.handle())
        , m_input(input)
        , m_design_width(design_width)
        , m_design_height(design_height)
    {
        if (design_width < 0 || design_height < 0)
        {
            throw std::invalid_argument(std::format("An interface can't be designed for {} x {}", design_width, design_height));
        }

        RECT client_rect { };
        GetClientRect(m_handle, &client_rect);

        m_width  = client_rect.right - client_rect.left;
        m_height = client_rect.bottom - client_rect.top;

        // WindowManager makes this while the window is still hidden, so it starts inactive. Showing the window makes
        // it active, which comes with WM_ACTIVATEAPP, as later changes do.
        m_active = GetForegroundWindow() == m_handle;

        m_input.set_display_scale(display_scale(GetDpiForWindow(m_handle)));
        fit_interface();

        // Store this instance on the window so the static procedure can forward messages to it.
        SetWindowLongPtrW(m_handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        SetWindowLongPtrW(m_handle, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(window_procedure));
    }

    WindowEvents::~WindowEvents()
    {
        KillTimer(m_handle, MOVING_TIMER);
        SetWindowLongPtrW(m_handle, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(DefWindowProcW));
        SetWindowLongPtrW(m_handle, GWLP_USERDATA, 0);
    }

    bool WindowEvents::process(const std::chrono::steady_clock::duration background_frame_time)
    {
        m_input.begin_frame();

        dispatch_messages();

        // Some drivers return from SwapBuffers at once while the window is minimized, so drawing on would keep a
        // core busy. Restoring it sends messages, as does closing it from the taskbar. The app gets one frame first,
        // to go silent in.
        while (m_returned_minimized && IsIconic(m_handle) && !m_close_requested)
        {
            WaitMessage();
            dispatch_messages();
        }

        // After begin_frame, so the input that comes meanwhile counts for the coming frame.
        wait_while_inactive(m_processed + background_frame_time);

        m_processed          = std::chrono::steady_clock::now();
        m_returned_minimized = IsIconic(m_handle) != FALSE;

        return !m_close_requested;
    }

    void WindowEvents::dispatch_messages()
    {
        MSG message { };

        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

        // Outside the window procedure, since an exception must not pass through Windows' own code.
        if (m_frame_error)
        {
            std::rethrow_exception(std::exchange(m_frame_error, nullptr));
        }
    }

    void WindowEvents::wait_while_inactive(const std::chrono::steady_clock::time_point until)
    {
        while (!m_active && !m_close_requested && std::chrono::steady_clock::now() < until)
        {
            m_waiter.wait_until(until);
            dispatch_messages();
        }
    }

    void WindowEvents::request_close()
    {
        m_close_requested = true;
    }

    void WindowEvents::set_frame_while_moving(std::function<void()> frame)
    {
        m_frame_while_moving = std::move(frame);
    }

    void WindowEvents::draw_frame_while_moving()
    {
        if (!m_frame_while_moving || m_frame_error)
        {
            return;
        }

        try
        {
            m_frame_while_moving();
        }
        catch (...)
        {
            m_frame_error = std::current_exception();

            // Ends Windows' loop for the drag, so process() returns and can throw it.
            KillTimer(m_handle, MOVING_TIMER);
            SendMessageW(m_handle, WM_CANCELMODE, 0, 0);
            return;
        }

        // As process() does, so the next frame's input starts from here.
        m_input.begin_frame();
    }

    bool WindowEvents::active() const
    {
        // Minimizing the window doesn't always make another app's active, and that can come later.
        return m_active && !IsIconic(m_handle);
    }

    int WindowEvents::width() const
    {
        return m_width;
    }

    int WindowEvents::height() const
    {
        return m_height;
    }

    LRESULT CALLBACK WindowEvents::window_procedure(const HWND window, const UINT message, const WPARAM w_param, const LPARAM l_param)
    {
        const auto events = reinterpret_cast<WindowEvents*>(GetWindowLongPtrW(window, GWLP_USERDATA));

        if (events == nullptr)
        {
            return DefWindowProcW(window, message, w_param, l_param);
        }

        return events->handle_message(message, w_param, l_param);
    }

    void WindowEvents::press_mouse_button(const MouseButton button)
    {
        m_input.set_mouse_button_down(button, true);

        // Keeps the mouse messages coming while a button is held, even when the mouse leaves the window.
        SetCapture(m_handle);
    }

    void WindowEvents::release_mouse_button(const MouseButton button)
    {
        m_input.set_mouse_button_down(button, false);

        if (!m_input.any_mouse_button_down())
        {
            ReleaseCapture();

            // A drag let go outside the window ends with the mouse outside, where no WM_MOUSELEAVE comes for it.
            POINT cursor { };
            RECT  client { };

            if (GetCursorPos(&cursor) && ScreenToClient(m_handle, &cursor) && GetClientRect(m_handle, &client) && !PtInRect(&client, cursor))
            {
                m_input.forget_mouse_position();
            }
        }
    }

    void WindowEvents::track_mouse_leaving()
    {
        if (m_tracking_mouse_leave)
        {
            return;
        }

        TRACKMOUSEEVENT request { .cbSize = sizeof(TRACKMOUSEEVENT), .dwFlags = TME_LEAVE, .hwndTrack = m_handle };

        m_tracking_mouse_leave = TrackMouseEvent(&request) != FALSE;
    }

    LRESULT WindowEvents::handle_message(const UINT message, const WPARAM w_param, const LPARAM l_param)
    {
        switch (message)
        {
            case WM_CLOSE:
                request_close();
                return 0;

            // The title bar or the window's edge is being dragged, in Windows' own loop. The timer draws frames
            // meanwhile, without waiting for the mouse to move.
            case WM_ENTERSIZEMOVE:
                if (m_frame_while_moving)
                {
                    SetTimer(m_handle, MOVING_TIMER, USER_TIMER_MINIMUM, nullptr);
                }

                return 0;

            case WM_EXITSIZEMOVE:
                KillTimer(m_handle, MOVING_TIMER);
                return 0;

            case WM_TIMER:
                if (w_param != MOVING_TIMER)
                {
                    return DefWindowProcW(m_handle, message, w_param, l_param);
                }

                draw_frame_while_moving();
                return 0;

            case WM_SIZE:
            {
                const int width  = LOWORD(l_param);
                const int height = HIWORD(l_param);

                // Minimizing reports a size of zero. Keep the last real size instead.
                if (w_param != SIZE_MINIMIZED && width > 0 && height > 0)
                {
                    m_width  = width;
                    m_height = height;

                    fit_interface();
                }

                return 0;
            }

            // The window moved to a monitor with another scale, or the scale changed. Windows suggests a rectangle
            // that keeps the window's apparent size there. Borderless fullscreen has no caption and already covers
            // its monitor, so it stays as it is.
            case WM_DPICHANGED:
            {
                // Before the window is resized for it, so the new size comes with the new scale. Both halves of
                // w_param hold the new DPI.
                m_input.set_display_scale(display_scale(LOWORD(w_param)));
                fit_interface();

                if ((GetWindowLongPtrW(m_handle, GWL_STYLE) & WS_CAPTION) != 0)
                {
                    const RECT& suggested = *reinterpret_cast<const RECT*>(l_param);

                    SetWindowPos(m_handle, nullptr, suggested.left, suggested.top, suggested.right - suggested.left, suggested.bottom - suggested.top,
                                 SWP_NOZORDER | SWP_NOACTIVATE);
                }

                return 0;
            }

            // The resolution changed, or a monitor was added or taken away. A fullscreen window would otherwise keep
            // its old size and place, no longer covering its monitor.
            case WM_DISPLAYCHANGE:
                m_window.fit_fullscreen_to_monitor();
                return 0;

            case WM_KEYDOWN:
                m_input.set_key_down(w_param, true);
                return 0;

            case WM_KEYUP:
                m_input.set_key_down(w_param, false);
                return 0;

            // The characters TranslateMessage makes from the keys, after the keyboard layout.
            case WM_CHAR:
                m_input.type_utf16(static_cast<wchar_t>(w_param));
                return 0;

            // Keys pressed with Alt (and F10) arrive as system keys. They still go to DefWindowProcW
            // so shortcuts such as Alt+F4 keep working.
            case WM_SYSKEYDOWN:
                m_input.set_key_down(w_param, true);
                return DefWindowProcW(m_handle, message, w_param, l_param);

            case WM_SYSKEYUP:
                m_input.set_key_down(w_param, false);
                return DefWindowProcW(m_handle, message, w_param, l_param);

            // Alt on its own, F10 and Alt with a letter open the window's menu bar, which the game doesn't have:
            // DefWindowProcW would wait in its menu loop, stopping the game until the next key, and beep for a
            // letter, such as the game's own Alt+Enter. Alt+Space still opens the window's system menu.
            case WM_SYSCOMMAND:
                if ((w_param & 0xFFF0) == SC_KEYMENU && l_param != ' ')
                {
                    return 0;
                }

                return DefWindowProcW(m_handle, message, w_param, l_param);

            case WM_KILLFOCUS:
                m_input.release_all();
                return DefWindowProcW(m_handle, message, w_param, l_param);

            // Another app's window became active, or this one did again.
            case WM_ACTIVATEAPP:
                m_active = w_param != FALSE;
                return 0;

            // Another window took the mouse capture without this one losing focus, so it gets the button-up messages
            // and a drag would stick. l_param is the window taking it: this one again when a second button goes
            // down, which changes nothing. After ReleaseCapture for the last button, the buttons are already up.
            case WM_CAPTURECHANGED:
                if (reinterpret_cast<HWND>(l_param) != m_handle && m_input.any_mouse_button_down())
                {
                    m_input.cancel_mouse_buttons();
                }

                return 0;

            case WM_LBUTTONDOWN:
                press_mouse_button(MouseButton::Left);
                return 0;

            case WM_LBUTTONUP:
                release_mouse_button(MouseButton::Left);
                return 0;

            case WM_RBUTTONDOWN:
                press_mouse_button(MouseButton::Right);
                return 0;

            case WM_RBUTTONUP:
                release_mouse_button(MouseButton::Right);
                return 0;

            case WM_MBUTTONDOWN:
                press_mouse_button(MouseButton::Middle);
                return 0;

            case WM_MBUTTONUP:
                release_mouse_button(MouseButton::Middle);
                return 0;

            // The position is in the low and high words as signed values, since it can be outside the window
            // (to the left or above) while the mouse is captured.
            case WM_MOUSEMOVE:
                m_input.move_mouse_to(static_cast<short>(LOWORD(l_param)), static_cast<short>(HIWORD(l_param)));
                track_mouse_leaving();
                return 0;

            // The mouse left the window, so nothing under it stays hovered. While a button is held the capture
            // keeps it followed outside, as for a drag, and the button's release forgets it if it ends outside.
            case WM_MOUSELEAVE:
                m_tracking_mouse_leave = false;

                if (!m_input.any_mouse_button_down())
                {
                    m_input.forget_mouse_position();
                }

                return 0;

            case WM_MOUSEWHEEL:
                m_input.turn_wheel(static_cast<float>(GET_WHEEL_DELTA_WPARAM(w_param)) / static_cast<float>(WHEEL_DELTA));
                return 0;

            default:
                return DefWindowProcW(m_handle, message, w_param, l_param);
        }
    }

    float WindowEvents::display_scale(const UINT dpi)
    {
        return dpi > 0 ? static_cast<float>(dpi) / static_cast<float>(USER_DEFAULT_SCREEN_DPI) : 1.0f;
    }

    void WindowEvents::fit_interface()
    {
        const float scale = m_input.display_scale();

        float fit = 1.0f;

        if (m_design_width > 0)
        {
            fit = std::min(fit, static_cast<float>(m_width) / (static_cast<float>(m_design_width) * scale));
        }

        if (m_design_height > 0)
        {
            fit = std::min(fit, static_cast<float>(m_height) / (static_cast<float>(m_design_height) * scale));
        }

        // Down to a step, so the design size always fits.
        fit = std::max(std::floor(fit * FIT_STEPS) / FIT_STEPS, SMALLEST_FIT);

        m_input.set_interface_scale(scale * fit);
    }
}
