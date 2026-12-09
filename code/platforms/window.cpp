#include "window.hpp"

namespace platform
{
    constexpr auto WINDOW_CLASS_NAME = L"GamesFrameworkWindow";

    Window::Window(const std::wstring& title, int width, int height)
        : m_instance(GetModuleHandleW(nullptr))
    {
        const WNDCLASSEXW window_class
        {
            .cbSize        = sizeof(WNDCLASSEXW),
            .style         = CS_HREDRAW | CS_VREDRAW | CS_OWNDC,
            .lpfnWndProc   = DefWindowProcW,
            .hInstance     = m_instance,
            .hIcon         = LoadIconW(nullptr, IDI_APPLICATION),
            .hCursor       = LoadCursorW(nullptr, IDC_ARROW),
            .lpszClassName = WINDOW_CLASS_NAME,
            .hIconSm       = LoadIconW(nullptr, IDI_APPLICATION)
        };

        if (RegisterClassExW(&window_class) == 0)
        {
            throw std::runtime_error(std::format("Failed to register window class (error {})", GetLastError()));
        }

        // Grow the outer window so the client area is exactly width x height.
        constexpr DWORD window_style = WS_OVERLAPPEDWINDOW;
        RECT window_rect { 0, 0, width, height };
        AdjustWindowRect(&window_rect, window_style, FALSE);

        const int window_width  = window_rect.right - window_rect.left;
        const int window_height = window_rect.bottom - window_rect.top;

        m_handle = CreateWindowExW(0, WINDOW_CLASS_NAME, title.c_str(), window_style, CW_USEDEFAULT, CW_USEDEFAULT, window_width, window_height, nullptr, nullptr, m_instance, nullptr);

        if (m_handle == nullptr)
        {
            const DWORD error = GetLastError();
            UnregisterClassW(WINDOW_CLASS_NAME, m_instance);
            throw std::runtime_error(std::format("Failed to create window (error {})", error));
        }
    }

    Window::~Window()
    {
        DestroyWindow(m_handle);
        UnregisterClassW(WINDOW_CLASS_NAME, m_instance);
    }

    void Window::show() const
    {
        ShowWindow(m_handle, SW_SHOW);
    }

    void Window::set_fullscreen(const bool fullscreen)
    {
        if (fullscreen == m_fullscreen)
        {
            return;
        }

        const LONG_PTR style = GetWindowLongPtrW(m_handle, GWL_STYLE);

        if (fullscreen)
        {
            MONITORINFO monitor { .cbSize = sizeof(MONITORINFO) };

            if (!GetWindowPlacement(m_handle, &m_windowed_placement) || !GetMonitorInfoW(MonitorFromWindow(m_handle, MONITOR_DEFAULTTONEAREST), &monitor))
            {
                std::println(stderr, "Couldn't find the monitor to go fullscreen on (error {})", GetLastError());
                return;
            }

            const RECT& area = monitor.rcMonitor;

            SetWindowLongPtrW(m_handle, GWL_STYLE, style & ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW));
            SetWindowPos(m_handle, HWND_TOP, area.left, area.top, area.right - area.left, area.bottom - area.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
        else
        {
            SetWindowLongPtrW(m_handle, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);

            // Back as it was shown, maximized or not, or still hidden if it hasn't been shown yet.
            WINDOWPLACEMENT placement = m_windowed_placement;

            if (!IsWindowVisible(m_handle))
            {
                placement.showCmd = SW_HIDE;
            }
            else if (placement.showCmd != SW_SHOWMAXIMIZED)
            {
                placement.showCmd = SW_SHOWNORMAL;
            }

            SetWindowPlacement(m_handle, &placement);
            SetWindowPos(m_handle, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }

        m_fullscreen = fullscreen;
    }

    bool Window::fullscreen() const
    {
        return m_fullscreen;
    }

    HWND Window::handle() const
    {
        return m_handle;
    }
}
