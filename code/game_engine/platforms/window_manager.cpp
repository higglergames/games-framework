#include "window_manager.hpp"

namespace platform
{
    WindowManager::WindowManager(const settings& settings)
    {
        m_window.create({ .title = settings.title, .width = settings.width, .height = settings.height });

        // The destructor doesn't run when the constructor throws, so what was made is taken down here.
        try
        {
            m_events.emplace(m_window, m_input, settings.design_width, settings.design_height);
            m_context.emplace(m_window, settings.opengl_major_version, settings.opengl_minor_version, settings.samples, settings.debug_context);
        }
        catch (...)
        {
            destroy();
            throw;
        }
    }

    WindowManager::~WindowManager()
    {
        destroy();
    }

    void WindowManager::destroy()
    {
        m_context.reset();
        m_events.reset();

        m_window.destroy();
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
        return *m_events;
    }

    WindowContext& WindowManager::context()
    {
        return *m_context;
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
