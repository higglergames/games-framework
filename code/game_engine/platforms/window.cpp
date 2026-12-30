#include "window.hpp"

#include "core/logger.hpp"

namespace platform
{
    namespace
    {
        constexpr auto  WINDOW_CLASS_NAME = L"GamesFrameworkWindow";
        constexpr DWORD WINDOW_STYLE      = WS_OVERLAPPEDWINDOW;

        // The number of the app's own icon in the executable, which app_icon.cmake gives it.
        constexpr WORD APP_ICON = 1;

        // The app's icon at a size, in pixels, or Windows' default one if it has none.
        class AppIcon
        {
        public:
            AppIcon(const HINSTANCE instance, const int width, const int height)
                : m_own(static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(APP_ICON), IMAGE_ICON, width, height, LR_DEFAULTCOLOR)))
            {
            }

            ~AppIcon()
            {
                if (m_own != nullptr)
                {
                    DestroyIcon(m_own);
                }
            }

            AppIcon(const AppIcon&)            = delete;
            AppIcon& operator=(const AppIcon&) = delete;

            [[nodiscard]] HICON handle() const
            {
                // Windows' own is shared, and isn't destroyed.
                return m_own != nullptr ? m_own : LoadIconW(nullptr, IDI_APPLICATION);
            }

        private:
            HICON m_own { };
        };

        // The window class every Window is made from, registered when the first one is made and unregistered when
        // the program ends, after the last one is gone, so any number of windows can share it.
        class WindowClass
        {
        public:
            explicit WindowClass(const HINSTANCE instance)
                : m_instance(instance)
                , m_icon(instance, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON))
                , m_small_icon(instance, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON))
            {
                const WNDCLASSEXW window_class
                {
                    .cbSize        = sizeof(WNDCLASSEXW),
                    .style         = CS_HREDRAW | CS_VREDRAW | CS_OWNDC,
                    .lpfnWndProc   = DefWindowProcW,
                    .hInstance     = m_instance,
                    .hIcon         = m_icon.handle(),
                    .hCursor       = LoadCursorW(nullptr, IDC_ARROW),
                    .lpszClassName = WINDOW_CLASS_NAME,
                    .hIconSm       = m_small_icon.handle()
                };

                if (RegisterClassExW(&window_class) == 0)
                {
                    throw std::runtime_error(std::format("Failed to register window class (error {})", GetLastError()));
                }
            }

            ~WindowClass()
            {
                UnregisterClassW(WINDOW_CLASS_NAME, m_instance);
            }

            WindowClass(const WindowClass&)            = delete;
            WindowClass& operator=(const WindowClass&) = delete;

            // Registers the class the first time it is asked for. If registering throws, the next window tries
            // again.
            static void ensure_registered(const HINSTANCE instance)
            {
                static const WindowClass window_class { instance };
            }

        private:
            HINSTANCE m_instance { };

            // In the taskbar and Alt+Tab, and in the window's title.
            AppIcon m_icon;
            AppIcon m_small_icon;
        };
    }

    Window::Window(const std::string_view title, const int width, const int height)
        : m_width(width)
        , m_height(height)
        , m_instance(GetModuleHandleW(nullptr))
    {
        // Before anything is made, since a size of 0 or less would divide by 0 when fitting it to the monitor.
        if (width <= 0 || height <= 0)
        {
            throw std::invalid_argument(std::format("A window needs a width and a height above 0, not {} x {}", width, height));
        }

        create();
        set_title(title);
    }

    Window::~Window()
    {
        assert(_handle == nullptr);
    }

    void Window::create()
    {
        assert(_handle == nullptr);

        make_process_dpi_aware();

        WindowClass::ensure_registered(m_instance);

        _handle = CreateWindowExW(0, WINDOW_CLASS_NAME, L"", WINDOW_STYLE, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, m_instance, nullptr);

        if (_handle == nullptr)
        {
            throw std::runtime_error(std::format("Failed to create window (error {})", GetLastError()));
        }

        try
        {
            fit_to_monitor();
        }
        catch (...)
        {
            destroy();
            throw;
        }
    }

    void Window::destroy()
    {
        if (_handle == nullptr)
        {
            return;
        }

        DestroyWindow(_handle);

        _handle     = nullptr;
        m_fullscreen = false;
    }

    void Window::set_fullscreen(const bool fullscreen)
    {
        if (fullscreen == m_fullscreen)
        {
            return;
        }

        const LONG_PTR style = GetWindowLongPtrW(_handle, GWL_STYLE);

        if (fullscreen)
        {
            std::optional<RECT> area;

            if (!GetWindowPlacement(_handle, &m_windowed_placement) || !(area = monitor_area()))
            {
                core::Logger::error("Couldn't find the monitor to go fullscreen on (error {})", GetLastError());
                return;
            }

            SetWindowLongPtrW(_handle, GWL_STYLE, style & ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW));

            // A maximized window is restored first, or it would stay maximized, and Windows fits maximized windows
            // to the work area whenever that changes, such as when the taskbar moves, which would leave a gap
            // beside it. The placement kept above still says maximized, so leaving fullscreen maximizes it again.
            if (IsZoomed(_handle))
            {
                ShowWindow(_handle, SW_SHOWNORMAL);
            }

            SetWindowPos(_handle, HWND_TOP, area->left, area->top, area->right - area->left, area->bottom - area->top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
        else
        {
            SetWindowLongPtrW(_handle, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);

            // Back as it was shown, maximized or not, or still hidden if it hasn't been shown yet.
            auto placement = m_windowed_placement;

            if (!IsWindowVisible(_handle))
            {
                placement.showCmd = SW_HIDE;
            }
            else if (placement.showCmd != SW_SHOWMAXIMIZED)
            {
                placement.showCmd = SW_SHOWNORMAL;
            }

            SetWindowPlacement(_handle, &placement);
            SetWindowPos(_handle, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }

        m_fullscreen = fullscreen;
    }

    void Window::fit_fullscreen_to_monitor() const
    {
        if (!m_fullscreen)
        {
            return;
        }

        const std::optional<RECT> area = monitor_area();

        if (!area)
        {
            core::Logger::error("Couldn't find the monitor to fit the fullscreen window to (error {})", GetLastError());
            return;
        }

        SetWindowPos(_handle, nullptr, area->left, area->top, area->right - area->left, area->bottom - area->top, SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE);
    }

    bool Window::fullscreen() const
    {
        return m_fullscreen;
    }

    HWND Window::handle() const
    {
        return _handle;
    }

    std::optional<RECT> Window::monitor_area() const
    {
        MONITORINFO monitor { .cbSize = sizeof(MONITORINFO) };

        if (!GetMonitorInfoW(MonitorFromWindow(_handle, MONITOR_DEFAULTTONEAREST), &monitor))
        {
            return std::nullopt;
        }

        return monitor.rcMonitor;
    }

    void Window::make_process_dpi_aware()
    {
        // Per-monitor v2: Windows doesn't stretch the window's bitmap, so OpenGL draws at the monitor's real
        // resolution, sizes and mouse positions are in physical pixels, and WM_DPICHANGED arrives when the window
        // moves to a monitor with another scale. It must be set before the process creates its first window.
        // ERROR_ACCESS_DENIED means it was already set, by an earlier window or a manifest.
        if (SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2) == FALSE && GetLastError() != ERROR_ACCESS_DENIED)
        {
            core::Logger::error("Couldn't make the window DPI aware (error {}), so it may be blurry when the display is scaled", GetLastError());
        }
    }

    void Window::fit_to_monitor() const
    {
        MONITORINFO monitor { .cbSize = sizeof(MONITORINFO) };

        if (!GetMonitorInfoW(MonitorFromWindow(_handle, MONITOR_DEFAULTTOPRIMARY), &monitor))
        {
            throw std::runtime_error(std::format("Failed to find the window's monitor (error {})", GetLastError()));
        }

        const UINT dpi = GetDpiForWindow(_handle);

        // From interface pixels to the monitor's.
        const double display_scale = static_cast<double>(dpi) / USER_DEFAULT_SCREEN_DPI;

        const double client_width  = m_width * display_scale;
        const double client_height = m_height * display_scale;

        // The title bar and borders, at the monitor's DPI.
        RECT frame { };
        AdjustWindowRectExForDpi(&frame, WINDOW_STYLE, FALSE, 0, dpi);

        const int frame_width  = frame.right - frame.left;
        const int frame_height = frame.bottom - frame.top;

        const RECT& work_area   = monitor.rcWork;
        const int   work_width  = work_area.right - work_area.left;
        const int   work_height = work_area.bottom - work_area.top;

        // Shrink the client area, keeping its shape, if the window wouldn't fit beside the taskbar.
        const double scale = std::min({ 1.0,
                                        (work_width - frame_width) / client_width,
                                        (work_height - frame_height) / client_height });

        const int window_width  = static_cast<int>(client_width * scale) + frame_width;
        const int window_height = static_cast<int>(client_height * scale) + frame_height;

        SetWindowPos(_handle, nullptr,
                     work_area.left + (work_width - window_width) / 2, work_area.top + (work_height - window_height) / 2,
                     window_width, window_height, SWP_NOZORDER | SWP_NOACTIVATE);
    }
}
