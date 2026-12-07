#pragma once

#include "mathematics/mat4.hpp"
#include "mathematics/ray.hpp"
#include "mathematics/vec3.hpp"

// A perspective camera looking from a position towards a target, with +y as up.
class Camera
{
public:
    struct settings
    {
        math::vec3 position;
        math::vec3 target;

        // The vertical angle the camera sees, in degrees.
        float field_of_view { 60.0f };
        float aspect_ratio  { 16.0f / 9.0f };
        float near_plane    { 0.1f };
        float far_plane     { 100.0f };
    };

    explicit Camera(const settings& settings);

    void set_position(const math::vec3& position);
    void set_target(const math::vec3& target);
    void set_aspect_ratio(float aspect_ratio);

    [[nodiscard]] const math::vec3& position() const;
    [[nodiscard]] const math::vec3& target() const;

    // The vertical angle the camera sees, in degrees.
    [[nodiscard]] float field_of_view() const;

    // Moves the world so it is seen from the camera.
    [[nodiscard]] math::mat4 view() const;

    // Projects what the camera sees onto the screen, with perspective.
    [[nodiscard]] math::mat4 projection() const;

    // The ray from the camera through a point on the screen, with a direction of length 1. x and y go from -1
    // to 1, from the left to the right edge and from the bottom to the top edge.
    [[nodiscard]] math::ray ray_through(float x, float y) const;

private:
    settings m_settings;
};
