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

        [[nodiscard]] HWND handle() const;

    private:
        HINSTANCE m_instance { };
        HWND      m_handle   { };
    };
}
