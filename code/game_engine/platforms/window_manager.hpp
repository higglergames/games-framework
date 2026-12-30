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
            std::string title;

            // The size of the client area at a display scale of 100%, without the title bar and borders: at a
            // scale of 150%, 1280 x 720 makes 1920 x 1080 of the monitor's pixels. It shrinks, keeping its shape,
            // if the window wouldn't fit on its monitor.
            int width  { 1280 };
            int height { 720 };

            // The size the interface is designed for, in interface pixels. In a window smaller than this, across or
            // down, the whole interface shrinks so that much of it still fits: see WindowInput::interface_scale().
            // It never grows in a larger one. 0 doesn't shrink it for that direction.
            int design_width  { };
            int design_height { };

            int opengl_major_version { 4 };
            int opengl_minor_version { 6 };

            // Multisample anti-aliasing samples per pixel. 1 turns it off.
            int samples { 1 };

            // Creates a debug context, so the driver checks every OpenGL call and reports mistakes through the
            // debug message callback. It slows the driver down, so it is only on by default in Debug builds.
#ifdef NDEBUG
            bool debug_context { };
#else
            bool debug_context { true };
#endif
        };

         explicit WindowManager(const settings& settings);
        ~WindowManager();

        // It owns a window and its context, which can't be copied.
        WindowManager(const WindowManager&)            = delete;
        WindowManager& operator=(const WindowManager&) = delete;

        [[nodiscard]] Window&        window();
        [[nodiscard]] WindowInput&   input();
        [[nodiscard]] WindowEvents&  events();
        [[nodiscard]] WindowContext& context();

        [[nodiscard]] const Window&      window() const;
        [[nodiscard]] const WindowInput& input() const;

    private:
        // Takes everything down in the order it needs: the context and the events first, as they use the window, which
        // is closed last.
        void destroy();

        Window      m_window;
        WindowInput m_input;

        // Always there once the constructor is done. Optional so that destroy() can end them before the window.
        std::optional<WindowEvents>  m_events;
        std::optional<WindowContext> m_context;
    };
}
