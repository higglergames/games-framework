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

    HWND Window::handle() const
    {
        return m_handle;
    }
}
