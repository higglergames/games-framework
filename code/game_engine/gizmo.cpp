#include "gizmo.hpp"

#include "mathematics/angles.hpp"

// The world's axes, in the order the handles use them.
constexpr std::array<math::vec3, 3> AXES
{{
    { 1.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f }
}};

constexpr std::array<char, 3> AXIS_NAMES { 'x', 'y', 'z' };

// Red, green and blue, in linear color.
constexpr std::array<core::rgb, 3> AXIS_COLORS
{{
    { 0.8f, 0.05f, 0.05f },
    { 0.1f, 0.6f,  0.05f },
    { 0.05f, 0.2f, 0.9f  }
}};

// Yellow, in linear color, like the outline of the object under the mouse.
constexpr core::rgb HIGHLIGHT_COLOR { 1.0f, 0.75f, 0.0f };

// Objects closer than this in front of the camera, or behind it, are sized as if they were this far, which
// keeps the size above 0.
constexpr float MINIMUM_DEPTH = 0.001f;

// How close the mouse ray has to pass to a handle to grab it, as a fraction of the gizmo's size. Wider than the
// handles look, so they are easy to grab.
constexpr float GRAB_DISTANCE = 0.06f;

// A move handle can't be dragged while its axis is within this angle of the way the mouse looks, about 6 degrees,
// as the sine of the angle. The axis is then so short on the screen that one pixel would move the object far.
constexpr float MINIMUM_MOVE_AXIS_SINE = 0.1f;

// A rotate ring whose plane is within this angle of the way the mouse looks, about 15 degrees, as the cosine of
// the angle between the axis and the mouse ray, is seen nearly edge-on. Its plane then crosses the mouse ray far
// away, or not at all above the horizon, so one pixel would turn the object a long way, and the drag follows the
// mouse across the screen instead. Beyond it, a pixel turns the object at most about 2.4 degrees.
constexpr float MINIMUM_TURN_AXIS_COSINE = 0.25f;

// How far one move drag can take the object, in distances from the camera to the object when the drag started.
// Near the axis's vanishing point on the screen, the mouse ray crosses the drag plane ever further away, and the
// object would follow it thousands of units off, where the shadow map, fitted around the whole scene, would be
// stretched so thin that the shadows disappear.
constexpr float LONGEST_MOVE = 4.0f;

// How many straight pieces the ring is split into to find how close a ray passes to it.
constexpr std::uint32_t RING_PICK_SEGMENTS = 64;

Gizmo::Gizmo(const settings& settings)
    : m_arrow(Geometry::arrow(16))
    , m_ring(Geometry::ring(64, 8))
    , m_settings(settings)
{
}

void Gizmo::set_viewport_height(const int height)
{
    m_viewport_height = std::max(height, 1);
}

bool Gizmo::update(const platform::WindowInput& input, const std::optional<math::ray>& mouse_ray, const Camera& camera, SceneObject& object)
{
    if (m_drag)
    {
        if (!input.is_mouse_button_down(platform::MouseButton::Left))
        {
            end_drag(object);
            m_drag.reset();

            // The handle under the mouse is found again at the next update, which may not come while the mouse
            // is over the interface, where the drag may have ended.
            m_hovered.reset();
        }
        else if (mouse_ray)
        {
            continue_drag(*mouse_ray, object);
        }

        return true;
    }

    // Only between drags, so a drag keeps doing what it started doing.
    if (input.is_key_down(platform::Key::W))
    {
        m_mode = GizmoMode::Translate;
    }
    else if (input.is_key_down(platform::Key::E))
    {
        m_mode = GizmoMode::Rotate;
    }

    m_hovered.reset();

    if (mouse_ray)
    {
        m_hovered = handle_under(*mouse_ray, object.position(), size(camera, object));
    }

    if (m_hovered && input.was_mouse_button_pressed(platform::MouseButton::Left))
    {
        m_drag = begin_drag(*m_hovered, *mouse_ray, object, size(camera, object));
    }

    return m_hovered.has_value();
}

bool Gizmo::dragging() const
{
    return m_drag.has_value();
}

void Gizmo::draw(const Renderer& renderer, const Camera& camera, const SceneObject& object) const
{
    const float      handle_size = size(camera, object);
    const math::mat4 placement   = math::mat4::translation(object.position()) * math::mat4::scaling({ handle_size, handle_size, handle_size });

    const std::optional<std::size_t> highlighted = m_drag ? std::optional { m_drag->axis } : m_hovered;
    const Mesh&                      mesh        = m_mode == GizmoMode::Translate ? m_arrow : m_ring;

    for (std::size_t axis = 0; axis < AXES.size(); ++axis)
    {
        const core::rgb& color = highlighted == axis ? HIGHLIGHT_COLOR : AXIS_COLORS[axis];

        renderer.draw_unlit(mesh, graphics::opengl::command_primitive::triangles, color, placement * orientation(axis));
    }
}

std::string Gizmo::drag_amount::label() const
{
    if (mode == GizmoMode::Translate)
    {
        return std::format("{} {:+.2f}", AXIS_NAMES[axis], amount);
    }

    // The degree sign spelled out in UTF-8, so it doesn't depend on how the compiler reads this file.
    return std::format("{} {:+.1f}\xC2\xB0", AXIS_NAMES[axis], math::radians_to_degrees(amount));
}

std::optional<Gizmo::drag_amount> Gizmo::dragged(const Camera& camera, const SceneObject& object) const
{
    if (!m_drag)
    {
        return std::nullopt;
    }

    const float handle_size = size(camera, object);

    if (m_mode == GizmoMode::Translate)
    {
        return drag_amount
        {
            .mode   = m_mode,
            .axis   = m_drag->axis,
            .amount = m_drag->distance,
            .anchor = object.position() + AXES[m_drag->axis] * handle_size
        };
    }

    return drag_amount
    {
        .mode   = m_mode,
        .axis   = m_drag->axis,
        .amount = m_drag->angle,
        .anchor = m_drag->start_position + m_drag->previous_direction * handle_size
    };
}

GizmoMode Gizmo::mode() const
{
    return m_mode;
}

float Gizmo::size(const Camera& camera, const SceneObject& object) const
{
    // How far in front of the camera the object is, along the way it looks. The perspective divides by this,
    // not by the straight distance, so objects away from the middle of the screen get the right size too.
    const float depth = std::max(math::vec3::dot(object.position() - camera.position(), camera.axes().forward), MINIMUM_DEPTH);

    // At that depth the screen's height covers this many world units, spread over the viewport's pixels.
    const float visible_height  = 2.0f * depth * camera.half_size_at_unit_depth().y;
    const float units_per_pixel = visible_height / static_cast<float>(m_viewport_height);

    return m_settings.size_in_pixels * units_per_pixel;
}

math::mat4 Gizmo::orientation(const std::size_t axis)
{
    switch (axis)
    {
        // A quarter turn clockwise around z takes y to x.
        case 0: return math::mat4::rotation(AXES[2], -core::pi / 2.0f);

        // A quarter turn counter-clockwise around x takes y to z.
        case 2: return math::mat4::rotation(AXES[0], core::pi / 2.0f);

        default: return math::mat4::identity();
    }
}

std::optional<float> Gizmo::offset_on_axis(const math::ray& ray, const math::vec3& centre, const math::vec3& axis, const math::vec3& plane_normal)
{
    const std::optional<float> distance = ray.intersect_plane(centre, plane_normal);

    if (!distance)
    {
        return std::nullopt;
    }

    return math::vec3::dot(ray.point_at(*distance) - centre, axis);
}

std::optional<math::vec3> Gizmo::direction_on_plane(const math::ray& ray, const math::vec3& centre, const math::vec3& axis)
{
    const std::optional<float> distance = ray.intersect_plane(centre, axis);

    if (!distance)
    {
        return std::nullopt;
    }

    const math::vec3 offset = ray.point_at(*distance) - centre;

    if (offset.length() == 0.0f)
    {
        return std::nullopt;
    }

    return offset.normalized();
}

float Gizmo::distance_to_ring(const math::ray& ray, const math::vec3& centre, const std::size_t axis, const float radius)
{
    // The ring lies along the other two axes.
    const math::vec3 across = AXES[(axis + 1) % 3] * radius;
    const math::vec3 along  = AXES[(axis + 2) % 3] * radius;

    float      closest  = std::numeric_limits<float>::max();
    math::vec3 previous = centre + across;

    for (std::uint32_t segment = 1; segment <= RING_PICK_SEGMENTS; ++segment)
    {
        const float      angle = 2.0f * core::pi * static_cast<float>(segment) / static_cast<float>(RING_PICK_SEGMENTS);
        const math::vec3 point = centre + across * std::cos(angle) + along * std::sin(angle);

        closest  = std::min(closest, ray.distance_to_segment(previous, point));
        previous = point;
    }

    return closest;
}

std::optional<std::size_t> Gizmo::handle_under(const math::ray& ray, const math::vec3& centre, const float handle_size) const
{
    std::optional<std::size_t> nearest;
    float                      nearest_distance = GRAB_DISTANCE * handle_size;

    for (std::size_t axis = 0; axis < AXES.size(); ++axis)
    {
        const float distance = m_mode == GizmoMode::Translate
            ? ray.distance_to_segment(centre, centre + AXES[axis] * handle_size)
            : distance_to_ring(ray, centre, axis, handle_size);

        if (distance < nearest_distance)
        {
            nearest          = axis;
            nearest_distance = distance;
        }
    }

    return nearest;
}

std::optional<Gizmo::drag> Gizmo::begin_drag(const std::size_t axis, const math::ray& ray, const SceneObject& object, const float handle_size) const
{
    // The plane's normal and the directions are worked out below, for the mode that uses them.
    drag started
    {
        .axis               = axis,
        .start_position     = object.position(),
        .start_rotation     = object.rotation(),
        .plane_normal       = { },
        .longest_move       = LONGEST_MOVE * (object.position() - ray.origin).length(),
        .previous_direction = { },
        .screen_normal      = { },
        .screen_start       = { },
        .screen_along       = { },
        .start_direction    = { },
        .radius             = handle_size
    };

    if (m_mode == GizmoMode::Translate)
    {
        // The plane holds the axis and faces the mouse ray as squarely as it can: its normal is the ray's
        // direction without the part along the axis. It stays the same for the whole drag, so the object
        // follows the mouse steadily.
        const math::vec3& axis_direction = AXES[axis];
        const math::vec3  across_axis    = ray.direction - axis_direction * math::vec3::dot(ray.direction, axis_direction);

        if (across_axis.length() < MINIMUM_MOVE_AXIS_SINE * ray.direction.length())
        {
            return std::nullopt;
        }

        started.plane_normal = across_axis.normalized();

        const std::optional<float> offset = offset_on_axis(ray, started.start_position, axis_direction, started.plane_normal);

        if (!offset)
        {
            return std::nullopt;
        }

        started.start_offset = *offset;
    }
    else if (const math::vec3& axis_direction = AXES[axis]; std::abs(math::vec3::dot(ray.direction.normalized(), axis_direction)) < MINIMUM_TURN_AXIS_COSINE)
    {
        started.across_screen = true;
        started.screen_normal = ray.direction.normalized();

        const std::optional<float> distance = ray.intersect_plane(started.start_position, started.screen_normal);

        if (!distance || started.radius <= 0.0f)
        {
            return std::nullopt;
        }

        started.screen_start = ray.point_at(*distance);
        started.screen_along = math::vec3::cross(started.screen_normal, axis_direction).normalized();

        // From the object towards the mouse along the ring's plane, or along the ring's line on the screen when
        // the mouse is on the object.
        const math::vec3 to_mouse = started.screen_start - started.start_position;
        const math::vec3 on_plane = to_mouse - axis_direction * math::vec3::dot(to_mouse, axis_direction);

        started.start_direction    = on_plane.length() > 0.0f ? on_plane.normalized() : started.screen_along;
        started.previous_direction = started.start_direction;
    }
    else
    {
        const std::optional<math::vec3> direction = direction_on_plane(ray, started.start_position, axis_direction);

        if (!direction)
        {
            return std::nullopt;
        }

        started.previous_direction = *direction;
    }

    return started;
}

void Gizmo::continue_drag(const math::ray& ray, SceneObject& object)
{
    drag&             current = *m_drag;
    const math::vec3& axis    = AXES[current.axis];

    if (m_mode == GizmoMode::Translate)
    {
        // The point of the axis under the mouse stays under the mouse.
        if (const std::optional<float> offset = offset_on_axis(ray, current.start_position, axis, current.plane_normal))
        {
            current.distance = std::clamp(*offset - current.start_offset, -current.longest_move, current.longest_move);

            object.set_position(current.start_position + axis * current.distance);
        }

        return;
    }

    if (current.across_screen)
    {
        const std::optional<float> distance = ray.intersect_plane(current.start_position, current.screen_normal);

        if (!distance)
        {
            return;
        }

        const math::vec3 moved = ray.point_at(*distance) - current.screen_start;

        current.angle              = math::vec3::dot(moved, current.screen_along) / current.radius;
        current.previous_direction = math::mat4::rotation(axis, current.angle).transform_direction(current.start_direction);

        object.set_rotation(math::mat4::rotation(axis, current.angle) * current.start_rotation);

        return;
    }

    const std::optional<math::vec3> direction = direction_on_plane(ray, current.start_position, axis);

    if (!direction)
    {
        return;
    }

    // The signed angle from the previous direction to this one, counter-clockwise around the axis. Adding up
    // the small steps lets a drag turn the object more than half a turn.
    const float sine   = math::vec3::dot(math::vec3::cross(current.previous_direction, *direction), axis);
    const float cosine = math::vec3::dot(current.previous_direction, *direction);

    current.angle             += std::atan2(sine, cosine);
    current.previous_direction = *direction;

    // Turned from where the drag started, so the small steps don't pile up rounding errors in the matrix.
    object.set_rotation(math::mat4::rotation(axis, current.angle) * current.start_rotation);
}

void Gizmo::end_drag(const SceneObject& object)
{
    const drag& finished = *m_drag;

    if (m_mode == GizmoMode::Translate)
    {
        const math::vec3& position = object.position();

        std::println("Moved {} to ({:.2f}, {:.2f}, {:.2f})", object.name(), position.x, position.y, position.z);
    }
    else
    {
        std::println("Turned {} by {:.1f} degrees around {}", object.name(), math::radians_to_degrees(finished.angle), AXIS_NAMES[finished.axis]);
    }
}
