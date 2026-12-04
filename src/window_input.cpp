#include "window_input.hpp"

bool WindowInput::is_key_down(Key key) const
{
    return m_keys_down[static_cast<std::uint8_t>(key)];
}

void WindowInput::set_key_down(WPARAM virtual_key, bool down)
{
    if (virtual_key < m_keys_down.size())
    {
        m_keys_down[virtual_key] = down;
    }
}

void WindowInput::release_all_keys()
{
    m_keys_down.fill(false);
}
