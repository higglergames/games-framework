#include "file_watcher.hpp"

#include "logger.hpp"
#include "utf8.hpp"
#include "platforms/file_system.hpp"

namespace
{
    // How often it looks at the file, which asks the disk.
    constexpr std::chrono::milliseconds LOOK_INTERVAL { 200 };
}

FileWatcher::FileWatcher(std::filesystem::path path, std::function<void(const std::filesystem::path&)> reload)
    : m_path(std::move(path))
    , m_reload(std::move(reload))
    , m_looked(std::chrono::steady_clock::now())
{
    const std::optional<std::filesystem::file_time_type> now = saved();

    if (!now)
    {
        throw std::runtime_error(std::format("There is no file {} to watch", Utf8::from_path(m_path)));
    }

    m_saved = *now;
}

void FileWatcher::update()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

    if (now - m_looked < LOOK_INTERVAL)
    {
        return;
    }

    m_looked = now;

    const std::optional<std::filesystem::file_time_type> last_saved = saved();

    // One still being written is left for a later look.
    if (!last_saved || *last_saved == m_saved || !platform::FileSystem::is_settled(m_path))
    {
        return;
    }

    m_saved = *last_saved;

    try
    {
        m_reload(m_path);

        Logger::info("Read {} again", Utf8::from_path(m_path));
    }
    catch (const std::runtime_error& error)
    {
        Logger::error("Kept things as they were: {}", error.what());
    }
}

std::optional<std::filesystem::file_time_type> FileWatcher::saved() const
{
    std::error_code error;

    const std::filesystem::file_time_type time = std::filesystem::last_write_time(m_path, error);

    return error ? std::nullopt : std::optional { time };
}
