#include "showcase.hpp"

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

        std::println("Playing the showcase {}: {} keys over {:g} seconds{}", m_path.string(), m_timeline->key_count(), m_timeline->end().count(), m_timeline->loops() ? ", looping" : "");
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

    // Kept within one play when it loops, so it keeps its precision however long it plays. The timeline wraps the
    // time the same way when sampling it.
    if (m_timeline->loops() && m_timeline->end() > std::chrono::duration<float>::zero())
    {
        m_time = std::chrono::duration<float> { std::fmod(m_time.count(), m_timeline->end().count()) };
    }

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

        std::filesystem::create_directories(m_path.parent_path());
        std::filesystem::copy_file(m_source_path, m_path, std::filesystem::copy_options::overwrite_existing);

        std::println("Recorded a showcase key at {:g} seconds in {}", time.count(), m_source_path.string());
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "Couldn't record a showcase key: {}", exception.what());
    }
}
