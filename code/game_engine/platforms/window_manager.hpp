#pragma once

#include "window.hpp"
#include "window_context.hpp"
#include "window_events.hpp"
#include "window_input.hpp"

namespace platform
{
    // Owns a window together with its input, events and OpenGL context.
    class WindowManager
    {
    public:
        struct settings
        {
            std::wstring title;

            // The size of the client area in interface pixels, without the title bar and borders: at a display
            // scale of 150%, 1280 x 720 makes 1920 x 1080 of the monitor's pixels. It shrinks, keeping its shape,
            // if the window wouldn't fit on its monitor.
            int width  { 1280 };
            int height { 720 };

            int opengl_major_version { 4 };
            int opengl_minor_version { 6 };

            // Multisample anti-aliasing samples per pixel. 1 turns it off.
            int samples { 1 };

            // Creates a debug context, so the driver checks every OpenGL call and reports mistakes through the
            // debug message callback. It slows the driver down, so it is only on by default in Debug builds.
#ifdef NDEBUG
            bool debug_context { false };
#else
            bool debug_context { true };
#endif
        };

        explicit WindowManager(const settings& settings);

        // It owns a window and its context, which can't be copied.
        WindowManager(const WindowManager&)            = delete;
        WindowManager& operator=(const WindowManager&) = delete;

        [[nodiscard]] Window&        window();
        [[nodiscard]] WindowInput&   input();
        [[nodiscard]] WindowEvents&  events();
        [[nodiscard]] WindowContext& context();

    private:
        // Members are created in this order and destroyed in reverse: the context and events go before
        // the input they write to and the window they are attached to.
        Window        m_window;
        WindowInput   m_input;
        WindowEvents  m_events;
        WindowContext m_context;
    };
}
