#include "showcase.hpp"

#include "platforms/file_system.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"

namespace
{
    // A new key goes this long after the last one, which can be changed in the file afterwards.
    constexpr std::chrono::duration<float> RECORDED_KEY_GAP { 4.0f };
}

Showcase::Showcase(const std::filesystem::path& app_directory, const bool playing)
    : m_path(app_directory / "cinematics" / "showcase.txt")
    , m_source_directory(core::utf8::to_path(SOURCE_DIRECTORY))
{
    if (playing)
    {
        m_timeline.emplace(m_path);

        core::Logger::info("Playing the showcase {}: {} keys over {:g} seconds{}", core::utf8::to_string(m_path), m_timeline->key_count(), m_timeline->end().count(), m_timeline->loops() ? ", looping" : "");
    }
}

bool Showcase::playing() const
{
    return m_timeline.has_value();
}

bool Showcase::update(const std::chrono::duration<float> elapsed, Camera& camera)
{
    if (!m_timeline)
    {
        return true;
    }

    m_time += elapsed * m_timeline->speed();

    // Kept within one play when it loops, so it keeps its precision however long it plays. The timeline wraps it,
    // so it does so as sampling does, wherever the first key is.
    m_time = m_timeline->wrapped(m_time);

    const CameraTimeline::pose pose = m_timeline->sample(m_time);

    camera.set_position(pose.position);
    camera.set_target(pose.target);

    return m_timeline->loops() || m_time < m_timeline->end();
}

void Showcase::record(const Camera& camera) const
{
    if (m_source_directory.empty())
    {
        core::Logger::info("Only Debug builds record showcase keys");

        return;
    }

    try
    {
        const auto path = (m_source_directory / "cinematics" / "showcase.txt").make_preferred();
        const auto time = CameraTimeline::record(path, camera, RECORDED_KEY_GAP);

        platform::FileSystem::make_folder_of(m_path);
        platform::FileSystem::copy_file(path, m_path);

        core::Logger::info("Recorded a showcase key at {:g} seconds in {}", time.count(), core::utf8::to_string(path));
    }
    catch (const std::exception& exception)
    {
        core::Logger::error("Couldn't record a showcase key: {}", exception.what());
    }
}
