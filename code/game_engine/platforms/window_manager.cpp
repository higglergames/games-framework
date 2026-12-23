#include "window_manager.hpp"

namespace platform
{
    WindowManager::WindowManager(const settings& settings)
        : m_window(settings.title, settings.width, settings.height)
        , m_events(m_window, m_input, settings.design_width, settings.design_height)
        , m_context(m_window, settings.opengl_major_version, settings.opengl_minor_version, settings.samples, settings.debug_context)
    {
    }

    Window& WindowManager::window()
    {
        return m_window;
    }

    WindowInput& WindowManager::input()
    {
        return m_input;
    }

    WindowEvents& WindowManager::events()
    {
        return m_events;
    }

    WindowContext& WindowManager::context()
    {
        return m_context;
    }

    const Window& WindowManager::window() const
    {
        return m_window;
    }

    const WindowInput& WindowManager::input() const
    {
        return m_input;
    }
}
