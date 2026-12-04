#pragma once

#include "window.hpp"
#include "window_input.hpp"

// Receives and handles the messages for a window, and passes keyboard messages to its input.
// It takes over the window's procedure while it exists, so it must be destroyed before the window.
class WindowEvents
{
public:
    WindowEvents(const Window& window, WindowInput& input);
    ~WindowEvents();

    WindowEvents(const WindowEvents&)            = delete;
    WindowEvents& operator=(const WindowEvents&) = delete;

    // Handles every pending message. Returns false once the window has been asked to close.
    [[nodiscard]] bool process();

    void request_close();

private:
    static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param);

    LRESULT handle_message(UINT message, WPARAM w_param, LPARAM l_param);

    HWND         m_window          = nullptr;
    WindowInput& m_input;
    bool         m_close_requested = false;
};
