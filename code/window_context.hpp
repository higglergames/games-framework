#pragma once

#include "window.hpp"

// An OpenGL core profile context for a window, with multisampling. It is made current on creation.
class WindowContext
{
public:
    // samples is the number of samples per pixel for multisample anti-aliasing. 1 turns it off.
    WindowContext(const Window& window, int major_version, int minor_version, int samples);
    ~WindowContext();

    WindowContext(const WindowContext&)            = delete;
    WindowContext& operator=(const WindowContext&) = delete;

    void swap_buffers() const;

private:
    // WGL extension functions, needed to choose a multisample pixel format and a core profile context.
    struct WglFunctions
    {
        BOOL  (WINAPI *choose_pixel_format)(HDC device_context, const int* int_attributes, const FLOAT* float_attributes, UINT max_formats, int* formats, UINT* format_count);
        HGLRC (WINAPI *create_context_attribs)(HDC device_context, HGLRC share_context, const int* attributes);
    };

    // Loading WGL extensions needs a current context, and a window's pixel format can only be set once,
    // so they are loaded through a hidden temporary window.
    static WglFunctions load_wgl_functions();

    static void  set_pixel_format(HDC device_context, const WglFunctions& wgl, int samples);
    static HGLRC create_context(HDC device_context, const WglFunctions& wgl, int major_version, int minor_version);

    HWND  m_window         = nullptr;
    HDC   m_device_context = nullptr;
    HGLRC m_context        = nullptr;
};
