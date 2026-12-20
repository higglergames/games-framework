#include "showcase.hpp"

#include "logger.hpp"
#include "utf8.hpp"

namespace
{
    // A new key goes this long after the last one, which can be changed in the file afterwards.
    constexpr std::chrono::duration<float> RECORDED_KEY_GAP { 4.0f };
}

Showcase::Showcase(const std::filesystem::path& app_directory, const bool playing)
    : m_path(app_directory / "cinematics" / "showcase.txt")
    , m_source_path((std::filesystem::path { SOURCE_DIRECTORY } / "cinematics" / "showcase.txt").make_preferred())
{
    if (playing)
    {
        m_timeline.emplace(m_path);

        Logger::info("Playing the showcase {}: {} keys over {:g} seconds{}", Utf8::from_path(m_path), m_timeline->key_count(), m_timeline->end().count(), m_timeline->loops() ? ", looping" : "");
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
    try
    {
        const std::chrono::duration<float> time = CameraTimeline::record(m_source_path, camera, RECORDED_KEY_GAP);

        if (m_path.has_parent_path())
        {
            std::filesystem::create_directories(m_path.parent_path());
        }

        std::filesystem::copy_file(m_source_path, m_path, std::filesystem::copy_options::overwrite_existing);

        Logger::info("Recorded a showcase key at {:g} seconds in {}", time.count(), Utf8::from_path(m_source_path));
    }
    catch (const std::exception& exception)
    {
        Logger::error("Couldn't record a showcase key: {}", exception.what());
    }
}
