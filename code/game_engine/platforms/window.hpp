#pragma once

namespace platform
{
    // TODO extend from a base class that lives in the platforms module core folder
    // A Win32 window. Messages are handled by WindowEvents. Any number can be open at once, made from one window
    // class.
    class Window
    {
    public:
        // width and height are the client area in interface pixels (see WindowInput::display_scale), without the
        // title bar and borders, so the window takes the same part of a monitor at any display scale. The window
        // is centred on its monitor, and the client area shrinks, keeping its shape, if it doesn't fit there. Both
        // must be above 0.
        Window(const std::wstring& title, int width, int height);
        ~Window();

        // Copying would leave two objects with the same window, and both would destroy it.
        Window(const Window&)            = delete;
        Window& operator=(const Window&) = delete;

        void show() const;

        // Fullscreen fills the monitor the window is mostly on, without a title bar or borders (borderless
        // fullscreen), so switching is quick and other windows can still come in front. Leaving it puts the
        // window back where it was, at its size, maximized or not. The window gets a WM_SIZE with its new size.
        // If the monitor can't be found, it stays a window and says why: fullscreen() tells which it is.
        void set_fullscreen(bool fullscreen);

        // While fullscreen, covers the monitor the window is mostly on again, such as after its resolution changed
        // or a monitor was unplugged. A window that isn't fullscreen is left as it is, since Windows keeps it on a
        // monitor itself.
        void fit_fullscreen_to_monitor() const;

        [[nodiscard]] bool fullscreen() const;

        [[nodiscard]] HWND handle() const;

    private:
        // The whole of the monitor the window is mostly on, or nothing if Windows can't say which it is.
        [[nodiscard]] std::optional<RECT> monitor_area() const;

        static void make_process_dpi_aware();

        void fit_to_monitor(int width, int height);

        HINSTANCE m_instance { };
        HWND      m_handle   { };

        bool m_fullscreen { };

        // Where the window was before it went fullscreen, to put it back.
        WINDOWPLACEMENT m_windowed_placement { .length = sizeof(WINDOWPLACEMENT) };
    };
}
