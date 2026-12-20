#pragma once

#include "window.hpp"

namespace platform
{
    // An OpenGL core profile context for a window, with multisampling, and optionally a debug context. It is made
    // current on creation, with vertical sync on, so swap_buffers() waits for the screen's next refresh and frames
    // come no faster than the screen shows them, unless the driver's own settings say otherwise.
    class WindowContext
    {
    public:
        // samples is the number of samples per pixel for multisample anti-aliasing. 1 turns it off.
        // debug asks the driver for a debug context, which validates every call and reports problems to a
        // debug message callback.
        WindowContext(const Window& window, int major_version, int minor_version, int samples, bool debug);
        ~WindowContext();

        // Copying would leave two objects with the same OpenGL context and device context, and both would free them.
        WindowContext(const WindowContext&)            = delete;
        WindowContext& operator=(const WindowContext&) = delete;

        void swap_buffers() const;

    private:
        // WGL extension functions, needed to choose a multisample pixel format and a core profile context.
        struct wgl_functions
        {
            BOOL  (WINAPI *choose_pixel_format)(HDC device_context, const int* int_attributes, const FLOAT* float_attributes, UINT max_formats, int* formats, UINT* format_count);
            HGLRC (WINAPI *create_context_attribs)(HDC device_context, HGLRC share_context, const int* attributes);
        };

        // Loading WGL extensions needs a current context, and a window's pixel format can only be set once,
        // so they are loaded through a hidden temporary window.
        static wgl_functions load_wgl_functions();

        static void  set_pixel_format(HDC device_context, const wgl_functions& wgl, int samples);
        static HGLRC create_context(HDC device_context, const wgl_functions& wgl, int major_version, int minor_version, bool debug);

        // Sets the current context's swap interval, or says why it can't. Without it, the game is left to the
        // driver's own setting.
        static void turn_on_vsync();

        HWND  m_window         { };
        HDC   m_device_context { };
        HGLRC m_context        { };
    };
}
