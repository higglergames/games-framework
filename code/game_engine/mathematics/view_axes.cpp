#include "view_axes.hpp"

namespace math
{
    namespace
    {
        // Below this sine of the angle between direction and up, their cross product is too short to give a
        // reliable right axis. It is about 0.06 degrees.
        constexpr auto MINIMUM_SINE    = 0.001f;

        constexpr vec3 DEFAULT_FORWARD { 0.0f, 0.0f, -1.0f };
        constexpr vec3 X_AXIS          { 1.0f, 0.0f, 0.0f };
        constexpr vec3 Z_AXIS          { 0.0f, 0.0f, 1.0f };
    }

    view_axes view_axes::looking(const vec3& direction, const vec3& up)
    {
        const vec3 forward = direction.length() > 0.0f ? direction.normalized() : DEFAULT_FORWARD;

        vec3 side = vec3::cross(forward, up);

        if (side.length() <= MINIMUM_SINE * up.length())
        {
            // Any axis at right angles to up will do, as long as it is always the same one. Crossing up with x
            // gives one unless up is along x, and then z does.
            const vec3 axis   = std::abs(up.x) < 0.9f * up.length() ? X_AXIS : Z_AXIS;
            const vec3 across = vec3::cross(up, axis);

            // A view tilting down to the pole leans the other way from one tilting up to it, so the stand-in is
            // turned around looking up. Otherwise right would flip at the pole looking up.
            const vec3 stand_in = vec3::dot(forward, up) > 0.0f ? across * -1.0f : across;

            side = vec3::cross(forward, stand_in);
        }

        const vec3 right = side.normalized();

        return { .forward = forward, .right = right, .up = vec3::cross(right, forward) };
    }
}
