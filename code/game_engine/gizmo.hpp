#pragma once

#include "camera.hpp"
#include "mesh.hpp"
#include "renderer.hpp"

#include "mathematics/mat4.hpp"
#include "mathematics/ray.hpp"
#include "mathematics/vec3.hpp"

#include "platforms/window_input.hpp"

// What dragging the gizmo's handles does.
enum class GizmoMode
{
    // Arrows that move the object along an axis.
    Translate,

    // Rings that turn the object around an axis.
    Rotate
};

// Moves and turns a scene object with the mouse, along and around the world's x, y and z axes, drawn in red,
// green and blue. It sits on the object's position and keeps the same size in pixels, however far away the
// object is and however big the window is.
//
//     W                            shows the arrows, for moving
//     E                            shows the rings, for turning
//     Left mouse drag on a handle  moves the object along the arrow, or turns it around the ring's axis
class Gizmo
{
public:
    struct settings
    {
        // The arrows' length and the rings' radius on screen.
        float size_in_pixels { 75.0f };
    };

    explicit Gizmo(const settings& settings);

    // It owns its meshes, which can't be copied.
    Gizmo(const Gizmo&)            = delete;
    Gizmo& operator=(const Gizmo&) = delete;

    // The height of the area the camera draws into, in pixels, so the handles can keep their size in pixels.
    void set_viewport_height(int height);

    // Moves or turns the object while a handle is dragged. mouse_ray goes through the mouse, and is nothing while
    // the mouse hasn't been over the window. Returns true while the mouse is on a handle or dragging one, so the
    // caller can leave the mouse alone.
    bool update(const platform::WindowInput& input, const std::optional<math::ray>& mouse_ray, const Camera& camera, SceneObject& object);

    // Whether a handle is being dragged. Keep updating it until the drag ends, even with the mouse over the
    // interface, or it never sees the button released.
    [[nodiscard]] bool dragging() const;

    // Draws the handles of the current mode on the object, with the unlit shader. The handle under the mouse or
    // being dragged is yellow. Draw it last, over a cleared depth buffer, so it shows in front of everything.
    void draw(Renderer& renderer, const Camera& camera, const SceneObject& object) const;

    [[nodiscard]] GizmoMode mode() const;

    // Switches between moving and turning. Ignored while a handle is dragged, so a drag keeps doing what it
    // started doing.
    void set_mode(GizmoMode mode);

    // Forgets the handle under the mouse, for while it isn't updated, such as with the mouse over the interface,
    // so no handle stays drawn as hovered.
    void forget_hover();

    // What the handle being dragged has done to the object so far.
    struct drag_amount
    {
        // Such as "x +1.25" or "y -45.0°", in UTF-8.
        [[nodiscard]] std::string label() const;

        GizmoMode   mode { };
        std::size_t axis { };

        // How far the object has moved along the axis, in world units, or turned around it, in radians,
        // counter-clockwise looking from the axis's tip towards the object.
        float amount { };

        // Where the mouse holds the handle, in the world: the arrow's tip, or the point of the ring under the
        // mouse. Labels go beside it.
        math::vec3 anchor { };
    };

    // What the drag has done so far, or nothing if no handle is being dragged.
    [[nodiscard]] std::optional<drag_amount> dragged(const Camera& camera, const SceneObject& object) const;

private:
    // A handle being dragged, and the object as it was when the drag started.
    struct drag
    {
        // 0, 1 or 2 for the x, y or z axis.
        std::size_t axis { };

        math::vec3 start_position { };
        math::mat4 start_rotation;

        // When moving: the plane the mouse ray is crossed with, which holds the axis and faces the way the mouse
        // looked when the drag started, as its normal. How far along the axis, from start_position, the mouse ray
        // crossed it then, and how far the object has moved since, at most longest_move either way.
        math::vec3 plane_normal { };
        float      start_offset { };
        float      distance     { };
        float      longest_move { };

        // When turning: from the object towards where the mouse ray crossed the ring's plane at the last update,
        // length 1, and the angle turned since the drag started.
        math::vec3 previous_direction { };
        float      angle              { };

        // When turning a ring seen nearly edge-on, the mouse is followed across the screen instead, on the plane
        // through the object that faced the mouse ray when the drag started: its normal, where the ray crossed it
        // then, and the way the ring's near side moves across it when turning counter-clockwise, length 1. One
        // ring radius of mouse movement that way turns the object 1 radian. The direction the drag started from
        // turns with it, for the label.
        bool       across_screen   { };
        math::vec3 screen_normal   { };
        math::vec3 screen_start    { };
        math::vec3 screen_along    { };
        math::vec3 start_direction { };
        float      radius          { };
    };

    // The arrows' length and the rings' radius in world units, so that on screen they are size_in_pixels long
    // where the object is.
    [[nodiscard]] float size(const Camera& camera, const SceneObject& object) const;

    // Turns the handle meshes, made around the y axis, to the axis with this index.
    [[nodiscard]] static math::mat4 orientation(std::size_t axis);

    // Where the ray crosses the plane through centre that faces plane_normal, measured along axis from centre.
    // Nothing if the ray runs along the plane or it is behind the ray.
    [[nodiscard]] static std::optional<float> offset_on_axis(const math::ray& ray, const math::vec3& centre, const math::vec3& axis, const math::vec3& plane_normal);

    // From centre towards where the ray crosses the plane through centre that faces axis, with length 1.
    // Nothing if the ray misses the plane or crosses it at centre.
    [[nodiscard]] static std::optional<math::vec3> direction_on_plane(const math::ray& ray, const math::vec3& centre, const math::vec3& axis);

    // How close the ray comes to the ring around axis through centre.
    [[nodiscard]] static float distance_to_ring(const math::ray& ray, const math::vec3& centre, std::size_t axis, float radius);

    // The axis of the handle of the current mode that the ray passes closest to, if it passes close enough to
    // grab it.
    [[nodiscard]] std::optional<std::size_t> handle_under(const math::ray& ray, const math::vec3& centre, float handle_size) const;

    // Nothing if the drag can't start from this ray, such as when it runs along the arrow. handle_size is the
    // rings' radius.
    [[nodiscard]] std::optional<drag> begin_drag(std::size_t axis, const math::ray& ray, const SceneObject& object, float handle_size) const;

    void continue_drag(const math::ray& ray, SceneObject& object);

    // Prints what the drag did to the object.
    void end_drag(const SceneObject& object);

    Mesh m_arrow;
    Mesh m_ring;

    settings m_settings;
    int      m_viewport_height { 1 };

    GizmoMode                  m_mode { GizmoMode::Translate };
    std::optional<std::size_t> m_hovered;
    std::optional<drag>        m_drag;
};
