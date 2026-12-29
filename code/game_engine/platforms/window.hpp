#pragma once

namespace platform
{
    // TODO extend from a base class that lives in the platforms module core folder
    class Window
    {
    public:
         Window(const std::wstring& title, int width, int height);
        ~Window();

        Window(const Window&) = delete;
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
