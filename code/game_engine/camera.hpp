#pragma once

#include "core/vec2.hpp"
#include "mathematics/mat4.hpp"
#include "mathematics/ray.hpp"
#include "mathematics/vec3.hpp"
#include "mathematics/view_axes.hpp"

// A perspective camera looking from a position towards a target, with +y as up.
class Camera
{
public:
    struct settings
    {
        math::vec3 position { };
        math::vec3 target   { };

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

    // The axes view() uses: forward towards the target, and right and up across the screen. They stay whole when
    // the camera looks straight up or down, or sits at its target.
    [[nodiscard]] math::view_axes axes() const;

    // How far the screen's edges are from its centre, one unit in front of the camera: x is half its width and
    // y half its height, as projection() sets them. At any other depth they are that many times larger.
    [[nodiscard]] core::vec2 half_size_at_unit_depth() const;

    // Projects what the camera sees onto the screen, with perspective.
    [[nodiscard]] math::mat4 projection() const;

    // The ray from the camera through a point on the screen, with a direction of length 1. x and y go from -1
    // to 1, from the left to the right edge and from the bottom to the top edge.
    [[nodiscard]] math::ray ray_through(float x, float y) const;

    // The ray from the camera through the centre of a pixel, counted from the top left corner of a window of width by
    // height pixels, such as the one under the mouse.
    [[nodiscard]] math::ray ray_through_pixel(int x, int y, int width, int height) const;

    // Where a point of the world shows on the screen, as ray_through takes it: x and y from -1 to 1, from the
    // left to the right edge and from the bottom to the top edge, or past them when it is off the screen. Nothing
    // if the point is level with the camera or behind it.
    [[nodiscard]] std::optional<core::vec2> screen_point(const math::vec3& point) const;

private:
    settings m_settings;
};
