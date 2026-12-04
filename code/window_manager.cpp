#include "window_manager.hpp"

WindowManager::WindowManager(const std::wstring& title, int width, int height, int opengl_major_version, int opengl_minor_version, int samples)
    : m_window(title, width, height)
    , m_events(m_window, m_input)
    , m_context(m_window, opengl_major_version, opengl_minor_version, samples)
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
