#pragma once

#include "matrix4.hpp"
#include "vector3.hpp"

// A perspective camera looking from a position towards a target, with +y as up.
class Camera
{
public:
    struct Settings
    {
        Vector3 position;
        Vector3 target;
        float   field_of_view_degrees = 60.0f;
        float   aspect_ratio          = 16.0f / 9.0f;
        float   near_plane            = 0.1f;
        float   far_plane             = 100.0f;
    };

    explicit Camera(const Settings& settings);

    void set_position(const Vector3& position);
    void set_target(const Vector3& target);
    void set_aspect_ratio(float aspect_ratio);

    // Moves the world so it is seen from the camera.
    [[nodiscard]] Matrix4 view() const;

    // Projects what the camera sees onto the screen, with perspective.
    [[nodiscard]] Matrix4 projection() const;

private:
    Settings m_settings;
};
