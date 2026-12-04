#pragma once

#include "window.hpp"
#include "window_context.hpp"
#include "window_events.hpp"
#include "window_input.hpp"

#include <string>

// Owns a window together with its input, events and OpenGL context.
class WindowManager
{
public:
    WindowManager(const std::wstring& title, int width, int height, int opengl_major_version, int opengl_minor_version, int samples);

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
