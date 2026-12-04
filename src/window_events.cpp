#include "window_events.hpp"

WindowEvents::WindowEvents(const Window& window, WindowInput& input)
    : m_window(window.handle())
    , m_input(input)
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

void WindowEvents::request_close()
{
    m_close_requested = true;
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
            request_close();
            return 0;

        case WM_KEYDOWN:
            m_input.set_key_down(w_param, true);
            return 0;

        case WM_KEYUP:
            m_input.set_key_down(w_param, false);
            return 0;

        // Keys pressed with Alt (and F10) arrive as system keys. They still go to DefWindowProcW
        // so shortcuts such as Alt+F4 keep working.
        case WM_SYSKEYDOWN:
            m_input.set_key_down(w_param, true);
            return DefWindowProcW(m_window, message, w_param, l_param);

        case WM_SYSKEYUP:
            m_input.set_key_down(w_param, false);
            return DefWindowProcW(m_window, message, w_param, l_param);

        case WM_KILLFOCUS:
            m_input.release_all_keys();
            return DefWindowProcW(m_window, message, w_param, l_param);

        default:
            return DefWindowProcW(m_window, message, w_param, l_param);
    }
}
