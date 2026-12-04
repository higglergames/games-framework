#pragma once

#include <windows.h>

#include <string>

// A Win32 window that owns its window class registration. Messages are handled by WindowEvents.
class Window
{
public:
    Window(const std::wstring& title, int width, int height);
    ~Window();

    Window(const Window&)            = delete;
    Window& operator=(const Window&) = delete;

    void show() const;

    [[nodiscard]] HWND handle() const;

private:
    HINSTANCE m_instance = nullptr;
    HWND      m_handle   = nullptr;
};
