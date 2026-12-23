#pragma once

#include "camera_pose.hpp"
#include "tween.hpp"

// A camera's move from one pose to another, around what it looks at: it turns the shorter way round, rises or sinks, and
// comes closer or goes further, rather than cutting straight through the air as CameraTimeline does between two keys.
// What it looks at moves in a straight line.
//
//     CameraMove entrance { start, rest, { .duration = std::chrono::duration<float> { 0.8f }, .easing = Easing::CubicInOut } };
//
//     entrance.update(elapsed);
//     camera.set_position(entrance.pose().position);
//     camera.set_target(entrance.pose().target);
//
// It ends exactly at the second pose, and stays there, so the same constants can say where the camera rests.
class CameraMove
{
public:
    // How long it takes, its easing, and how long it waits first.
    using settings = Tween<float>::settings;

    // At the first pose, about to move to the second. For one that starts later, call finish(), and restart() when it is
    // time. In both poses the camera must be away from what it looks at.
    CameraMove(const camera_pose& from, const camera_pose& to, const settings& settings);

    // Moves it on by the time that has passed since the last update.
    void update(std::chrono::duration<float> elapsed);

    // Starts again from the first pose.
    void restart();

    // Jumps to the second pose.
    void finish();

    // Whether it has got to the second pose.
    [[nodiscard]] bool finished() const;

    // Where the camera is now.
    [[nodiscard]] camera_pose pose() const;

private:
    // Where the camera is around its target.
    struct orbit
    {
        // The angle around the y axis, 0 looking from +z.
        float yaw { };

        // The angle above the target's horizontal plane, up to a quarter turn either way.
        float pitch { };

        float distance { };
    };

    [[nodiscard]] static orbit orbit_of(const camera_pose& pose);

    // Whether the orbit is straight above or below its target, where every yaw is the same place.
    [[nodiscard]] static bool is_vertical(const orbit& orbit);

    camera_pose m_from;
    camera_pose m_to;

    orbit m_from_orbit;
    orbit m_to_orbit;

    // How far along the move is, from 0 to 1, or a little past them with an easing that overshoots.
    Tween<float> m_progress;
};
