#include "window_manager.hpp"

namespace platform
{
    WindowManager::WindowManager(const settings& settings)
        : m_window(settings.title, settings.width, settings.height)
        , m_events(m_window, m_input)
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
}
