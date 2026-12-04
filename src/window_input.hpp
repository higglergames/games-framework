#pragma once

#include <windows.h>

#include <array>
#include <cstdint>

// Keys use their Win32 virtual key codes as values.
enum class Key : std::uint8_t
{
    Escape = VK_ESCAPE
};

// Holds the keyboard state of a window. WindowEvents updates it from the window's messages.
class WindowInput
{
public:
    [[nodiscard]] bool is_key_down(Key key) const;

    void set_key_down(WPARAM virtual_key, bool down);

    // Releases every key, for when the window loses focus and stops receiving key up messages.
    void release_all_keys();

private:
    std::array<bool, 256> m_keys_down { };
};
