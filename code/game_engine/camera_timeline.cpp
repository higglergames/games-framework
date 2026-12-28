#include "camera_timeline.hpp"

#include "files/line_parser.hpp"
#include "files/text_file.hpp"
#include "platforms/file_replacer.hpp"
#include "platforms/file_system.hpp"

#include "core/utf8.hpp"

constexpr auto FILE_VERSION = 1;

// The fastest a showcase plays. Far faster than anyone would watch, and small enough that a frame's step is
// always a number.
constexpr auto MAXIMUM_SPEED = 1000.0f;

namespace
{
    // Reads a camera timeline's file, as CameraTimeline describes.
    class CameraTimelineReader : public LineParser
    {
    public:
        struct key
        {
            std::chrono::duration<float> time { };

            core::vec3 position { };
            core::vec3 target   { };

            Easing easing { Easing::Linear };
        };

        struct result
        {
            // Whether the file has a version line, which one that is empty or only has comments doesn't.
            bool has_version { };

            TimelineCurve curve { TimelineCurve::Smooth };
            bool          loop  { };
            float         speed { 1.0f };

            std::vector<key> keys;
        };

        explicit CameraTimelineReader(const TextFile& file)
            : LineParser(file.path())
        {
            parse(file.content());
        }

        [[nodiscard]] result take_result()
        {
            return std::move(m_result);
        }

    private:
        void parse_line(std::string_view line) override
        {
            const std::string_view keyword = take_word(line);

            if (keyword.empty())
            {
                return;
            }

            if (!m_result.has_version && keyword != "version")
            {
                fail("The first line isn't the version");
            }

            if (keyword == "version")
            {
                if (const std::string_view version = take_word(line); version != std::format("{}", FILE_VERSION))
                {
                    fail(std::format("Version {} can't be read, only {}", version, FILE_VERSION));
                }

                m_result.has_version = true;
            }
            else if (keyword == "curve")
            {
                const std::string_view curve = take_word(line);

                if (curve == "smooth")
                {
                    m_result.curve = TimelineCurve::Smooth;
                }
                else if (curve == "linear")
                {
                    m_result.curve = TimelineCurve::Linear;
                }
                else
                {
                    fail(std::format("Unknown curve '{}', which is smooth or linear", curve));
                }
            }
            else if (keyword == "loop")
            {
                m_result.loop = true;
            }
            else if (keyword == "speed")
            {
                m_result.speed = parse_float(take_word(line));

                // At most MAXIMUM_SPEED, so a frame's step stays a number however long the frame is.
                if (m_result.speed <= 0.0f || m_result.speed > MAXIMUM_SPEED)
                {
                    fail(std::format("The speed has to be more than 0 and at most {:g}", MAXIMUM_SPEED));
                }
            }
            else if (keyword == "key")
            {
                key key;

                key.time     = std::chrono::duration<float> { parse_float(take_word(line)) };
                key.position = take_vec3(line);
                key.target   = take_vec3(line);

                if (const std::string_view easing = take_word(line); !easing.empty())
                {
                    const std::optional<Easing> found = Ease::from_name(easing);

                    if (!found)
                    {
                        fail(std::format("Unknown easing '{}'", easing));
                    }

                    key.easing = *found;
                }

                if (key.time.count() < 0.0f)
                {
                    fail("A key's time can't be before 0");
                }

                m_result.keys.push_back(key);
            }
            else
            {
                fail(std::format("Unknown keyword '{}'", keyword));
            }

            if (!trim(line).empty())
            {
                fail(std::format("'{}' is left over", trim(line)));
            }
        }

        result m_result;
    };

    CameraTimelineReader::result read(const std::filesystem::path& path)
    {
        return CameraTimelineReader { TextFile { path } }.take_result();
    }
}

// The timelines start empty, and are replaced below once the file says how they play.
CameraTimeline::CameraTimeline(const std::filesystem::path& path)
    : m_positions(Timeline<core::vec3>::settings { })
    , m_targets(Timeline<core::vec3>::settings { })
{
    const CameraTimelineReader::result result = read(path);

    if (result.keys.empty())
    {
        throw std::runtime_error(std::format("The camera timeline {} has no keys", core::utf8::to_string(path)));
    }

    const Timeline<core::vec3>::settings settings { .curve = result.curve, .loop = result.loop };

    m_positions = Timeline<core::vec3> { settings };
    m_targets   = Timeline<core::vec3> { settings };
    m_speed     = result.speed;

    for (const CameraTimelineReader::key& key : result.keys)
    {
        m_positions.add({ .time = key.time, .value = key.position, .easing = key.easing });
        m_targets.add({ .time = key.time, .value = key.target, .easing = key.easing });
    }
}

CameraTimeline::pose CameraTimeline::sample(const std::chrono::duration<float> time) const
{
    return { .position = m_positions.sample(time), .target = m_targets.sample(time) };
}

float CameraTimeline::speed() const
{
    return m_speed;
}

bool CameraTimeline::loops() const
{
    return m_positions.timeline_settings().loop;
}

std::chrono::duration<float> CameraTimeline::end() const
{
    return m_positions.end();
}

std::chrono::duration<float> CameraTimeline::wrapped(const std::chrono::duration<float> time) const
{
    // The targets have keys at the same times, so they wrap the same way.
    return m_positions.wrapped(time);
}

std::size_t CameraTimeline::key_count() const
{
    return m_positions.keys().size();
}

std::chrono::duration<float> CameraTimeline::record(const std::filesystem::path& path, const Camera& camera, const std::chrono::duration<float> gap)
{
    std::chrono::duration<float> time { };
    std::string                  text;
    bool                         has_version { };

    if (platform::FileSystem::exists(path))
    {
        const CameraTimelineReader::result existing = read(path);

        for (const CameraTimelineReader::key& key : existing.keys)
        {
            time = std::max(time, key.time + gap);
        }

        has_version = existing.has_version;
        text        = TextFile { path }.content();

        if (!text.empty() && !text.ends_with('\n'))
        {
            text += '\n';
        }
    }
    else
    {
        platform::FileSystem::make_folder_of(path);
    }

    // Also into a file that is empty or only has comments, which are kept, as it can't be read without a version.
    if (!has_version)
    {
        text += std::format("# A camera timeline, as CameraTimeline describes.\nversion {}\ncurve smooth\nloop\nspeed 1\n", FILE_VERSION);
    }

    const auto& position = camera.position();
    const auto& target   = camera.target();

    text += std::format("key {:g}  {:.2f} {:.2f} {:.2f}  {:.2f} {:.2f} {:.2f}  linear\n", time.count(), position.x, position.y, position.z, target.x, target.y, target.z);

    // In one step, so a crash or a full disk part-way leaves the timeline as it was rather than cut off.
    try
    {
        platform::FileReplacer { path }.replace(text);
    }
    catch (const std::runtime_error& error)
    {
        throw std::runtime_error(std::format("Couldn't write the camera timeline {}: {}", core::utf8::to_string(path), error.what()));
    }

    return time;
}
