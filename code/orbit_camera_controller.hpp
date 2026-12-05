#pragma once

#include "camera.hpp"
#include "vec3.hpp"
#include "window_input.hpp"

// Moves a camera like the viewport camera of an editor such as Blender, orbiting around a target point:
//
//     Middle mouse drag            orbits around the target
//     Shift + middle mouse drag    pans, moving the target and the camera together
//     Mouse wheel                  zooms towards or away from the target
class OrbitCameraController
{
public:
    struct settings
    {
        // Radians turned per pixel the mouse moves.
        float orbit_speed { 0.005f };

        // How far the target moves per pixel, as a fraction of the distance to it, so panning feels the same
        // close up and far away.
        float pan_speed { 0.0012f };

        // The distance is multiplied by this for each wheel notch towards the target, and divided by it for
        // each notch away.
        float zoom_step { 0.85f };

        float minimum_distance { 0.5f };
        float maximum_distance { 80.0f };
    };

    // Starts from the camera's current position and target.
    OrbitCameraController(const Camera& camera, const settings& settings);

    // Moves the camera by the mouse input from the last WindowEvents::process().
    void update(const WindowInput& input, Camera& camera);

private:
    // From the target to the camera.
    [[nodiscard]] vec3 offset() const;

    settings m_settings;
    vec3     m_target;
    float    m_distance { };

    // The angle around the y axis, 0 looking from +z.
    float m_yaw { };

    // The angle above the target's horizontal plane, positive looking down at it.
    float m_pitch { };
};
