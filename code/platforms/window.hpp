#pragma once

#include <windows.h>

namespace platform
{
    // TODO extend from a base class that lives in the platforms module core folder
    // A Win32 window that owns its window class registration. Messages are handled by WindowEvents.
    class Window
    {
    public:
        Window(const std::wstring& title, int width, int height);
        ~Window();

        // Copying would leave two objects with the same window, and both would destroy it.
        Window(const Window&)            = delete;
        Window& operator=(const Window&) = delete;

        void show() const;

        // Fullscreen fills the monitor the window is mostly on, without a title bar or borders (borderless
        // fullscreen), so switching is quick and other windows can still come in front. Leaving it puts the
        // window back where it was, at its size, maximized or not. The window gets a WM_SIZE with its new size.
        void set_fullscreen(bool fullscreen);

        [[nodiscard]] bool fullscreen() const;

        [[nodiscard]] HWND handle() const;

    private:
        HINSTANCE m_instance { };
        HWND      m_handle   { };

        bool m_fullscreen { };

        // Where the window was before it went fullscreen, to put it back.
        WINDOWPLACEMENT m_windowed_placement { .length = sizeof(WINDOWPLACEMENT) };
    };
}
