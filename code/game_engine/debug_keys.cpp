#include "debug_keys.hpp"

#include "files/png_file.hpp"
#include "opengl/framebuffer.hpp"
#include "platforms/file_system.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"

namespace
{
#ifdef NDEBUG
    constexpr bool ENABLED = false;
#else
    constexpr bool ENABLED = true;
#endif
}

DebugKeys::DebugKeys(std::filesystem::path screenshots_directory)
    : m_screenshots_directory(std::move(screenshots_directory))
{
}

std::chrono::duration<float> DebugKeys::update(const platform::WindowInput& input, const std::chrono::duration<float> elapsed)
{
    if constexpr (!ENABLED)
    {
        return elapsed;
    }

    if (input.was_key_pressed(platform::Key::F5))
    {
        m_clock.toggle_pause();

        core::Logger::info("{}", m_clock.paused() ? "Paused" : "Going on");
    }

    if (input.was_key_pressed(platform::Key::F6))
    {
        m_clock.step();
    }

    if (input.was_key_pressed(platform::Key::F7))
    {
        m_clock.slow_down();

        core::Logger::info("Speed {:g}", m_clock.speed());
    }

    if (input.was_key_pressed(platform::Key::F8))
    {
        m_clock.speed_up();

        core::Logger::info("Speed {:g}", m_clock.speed());
    }

    if (input.was_key_pressed(platform::Key::F9))
    {
        m_screenshot_asked = true;
    }

    // The time a picture took to save isn't the game's.
    const auto saved = std::exchange(m_screenshot_saved, false);

    return m_clock.advance(saved ? std::chrono::duration<float>::zero() : elapsed);
}

void DebugKeys::finish_frame(const OpenGLFunctions& opengl, const int width, const int height)
{
    if (!std::exchange(m_screenshot_asked, false))
    {
        return;
    }

    m_screenshot_saved = true;

    try
    {
        const auto path = next_screenshot_path();

        platform::FileSystem::make_folder_of(path);
        PngFile::write(Framebuffer::read_window(opengl, width, height), path, { });

        core::Logger::info("Saved {}", core::utf8::to_string(path));
    }
    catch (const std::runtime_error& error)
    {
        core::Logger::error("Couldn't save a picture of the window: {}", error.what());
    }
}

std::filesystem::path DebugKeys::next_screenshot_path()
{
    std::filesystem::path path;

    do
    {
        ++m_screenshot_number;
        path = m_screenshots_directory / std::format("screenshot_{:03}.png", m_screenshot_number);
    }
    while (platform::FileSystem::exists(path));

    return path;
}
