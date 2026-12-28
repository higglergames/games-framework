#pragma once

#include "camera.hpp"
#include "camera_timeline.hpp"

// The showcase: the camera flying along cinematics/showcase.txt, with only the scene on the screen, as a demo reel
// of the framework.
//
// Outside the showcase, in Debug builds, the camera where it is can be recorded as a key at the end of the
// repository's copy of the file, and of the one beside the executable, so the showcase plays it without building
// again.
class Showcase
{
public:
    // Plays the file beside the executable when playing, which throws if it can't be read. Otherwise it only
    // records.
    Showcase(const std::filesystem::path& app_directory, bool playing);

    [[nodiscard]] bool playing() const;

    // Moves the camera on along the timeline, by elapsed times the timeline's speed. False once a timeline that
    // doesn't loop has ended.
    [[nodiscard]] bool update(std::chrono::duration<float> elapsed, Camera& camera);

    // Adds the camera where it is as a key, a gap after the last one, and says what happened. Only in Debug builds,
    // as the others don't know where the repository is.
    void record(const Camera& camera) const;

private:
    // The file the showcase plays, beside the executable.
    std::filesystem::path m_path;

    // The repository's folder, whose copy of the file keys are recorded into. Empty outside Debug builds.
    std::filesystem::path m_source_directory;

    // Only while playing.
    std::optional<CameraTimeline> m_timeline;
    std::chrono::duration<float>  m_time { };
};
