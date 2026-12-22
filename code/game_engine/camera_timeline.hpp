#pragma once

#include "camera.hpp"
#include "mathematics/vec3.hpp"
#include "timeline.hpp"

// A camera's moves over time, read from a text file, for showcases and cutscenes: where the camera is and what it
// looks at, at keys in time, with the camera gliding between them.
//
//     # Comments start with #.
//     version 1
//     curve smooth
//     loop
//     speed 1
//     key 0  10 8 18  0 1.5 0  linear
//     key 4  0 3 12   0 1.5 0  sine_in_out
//
// curve is smooth or linear, loop is there or not, and speed plays it faster or slower, 1 being as the keys'
// times say, up to 1000. Each key is its time in seconds, the camera's position, the point it looks at, and
// optionally an easing name as Ease::name gives it, linear if there is none: how the camera moves towards it
// from the key before.
class CameraTimeline
{
public:
    // Where the camera is and what it looks at.
    struct pose
    {
        math::vec3 position { };
        math::vec3 target   { };
    };

    // Reads the file. Throws if it can't be read, has a mistake, saying on which line, or has no keys.
    explicit CameraTimeline(const std::filesystem::path& path);

    // The camera at the time played, in seconds as the keys count them.
    [[nodiscard]] pose sample(std::chrono::duration<float> time) const;

    // How much faster than its keys' times to play it.
    [[nodiscard]] float speed() const;

    [[nodiscard]] bool loops() const;

    // The last key's time.
    [[nodiscard]] std::chrono::duration<float> end() const;

    // The time within one play, as sample plays it, which keeps a looping time from growing and losing precision.
    // When it loops, it is from the first key's time up to the last's; otherwise the time as it is.
    [[nodiscard]] std::chrono::duration<float> wrapped(std::chrono::duration<float> time) const;

    [[nodiscard]] std::size_t key_count() const;

    // Adds the camera as a new key at the end of the file, gap after the last key, or at 0 if there is none. A new
    // file, or one that is empty or only has comments, gets a smooth, looping, normal speed header first. Returns
    // the new key's time. The file is replaced in one step, so it is never left half written; throws, with the
    // reason, if it couldn't be.
    static std::chrono::duration<float> record(const std::filesystem::path& path, const Camera& camera, std::chrono::duration<float> gap);

private:
    Timeline<math::vec3> m_positions;
    Timeline<math::vec3> m_targets;

    float m_speed { 1.0f };
};
