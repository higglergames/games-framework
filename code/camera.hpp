#pragma once

#include "mat4.hpp"
#include "vec3.hpp"

// A perspective camera looking from a position towards a target, with +y as up.
class Camera
{
public:
    struct settings
    {
        vec3  position;
        vec3  target;

        // The vertical angle the camera sees, in degrees.
        float field_of_view { 60.0f };
        float aspect_ratio  { 16.0f / 9.0f };
        float near_plane    { 0.1f };
        float far_plane     { 100.0f };
    };

    explicit Camera(const settings& settings);

    void set_position(const vec3& position);
    void set_target(const vec3& target);
    void set_aspect_ratio(float aspect_ratio);

    [[nodiscard]] const vec3& position() const;
    [[nodiscard]] const vec3& target() const;

    // Moves the world so it is seen from the camera.
    [[nodiscard]] mat4 view() const;

    // Projects what the camera sees onto the screen, with perspective.
    [[nodiscard]] mat4 projection() const;

private:
    settings m_settings;
};
