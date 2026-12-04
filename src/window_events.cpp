#include "window_events.hpp"

WindowEvents::WindowEvents(const Window& window)
    : m_window(window.handle())
{
    // Store this instance on the window so the static procedure can forward messages to it.
    SetWindowLongPtrW(m_window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    SetWindowLongPtrW(m_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(window_procedure));
}

WindowEvents::~WindowEvents()
{
    SetWindowLongPtrW(m_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(DefWindowProcW));
    SetWindowLongPtrW(m_window, GWLP_USERDATA, 0);
}

bool WindowEvents::process()
{
    MSG message { };

    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return !m_close_requested;
}

LRESULT CALLBACK WindowEvents::window_procedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
    const auto events = reinterpret_cast<WindowEvents*>(GetWindowLongPtrW(window, GWLP_USERDATA));

    if (events == nullptr)
    {
        return DefWindowProcW(window, message, w_param, l_param);
    }

    return events->handle_message(message, w_param, l_param);
}

LRESULT WindowEvents::handle_message(UINT message, WPARAM w_param, LPARAM l_param)
{
    switch (message)
    {
        case WM_CLOSE:
            m_close_requested = true;
            return 0;

        default:
            return DefWindowProcW(m_window, message, w_param, l_param);
    }
}
