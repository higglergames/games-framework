#pragma once

#include "window.hpp"

// Receives and handles the messages for a window. It takes over the window's procedure while it exists,
// so it must be destroyed before the window.
class WindowEvents
{
public:
    explicit WindowEvents(const Window& window);
    ~WindowEvents();

    WindowEvents(const WindowEvents&)            = delete;
    WindowEvents& operator=(const WindowEvents&) = delete;

    // Handles every pending message. Returns false once the window has been asked to close.
    [[nodiscard]] bool process();

private:
    static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param);

    LRESULT handle_message(UINT message, WPARAM w_param, LPARAM l_param);

    HWND m_window          = nullptr;
    bool m_close_requested = false;
};
