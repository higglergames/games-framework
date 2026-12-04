#pragma once

#include "window.hpp"

// An OpenGL core profile context for a window. It is made current on creation.
class WindowContext
{
public:
    WindowContext(const Window& window, int major_version, int minor_version);
    ~WindowContext();

    WindowContext(const WindowContext&)            = delete;
    WindowContext& operator=(const WindowContext&) = delete;

    void swap_buffers() const;

private:
    static void  set_pixel_format(HDC device_context);
    static HGLRC create_context(HDC device_context, int major_version, int minor_version);

    HWND  m_window         = nullptr;
    HDC   m_device_context = nullptr;
    HGLRC m_context        = nullptr;
};
