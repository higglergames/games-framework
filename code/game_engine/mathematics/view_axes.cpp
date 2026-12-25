#include "view_axes.hpp"

namespace math
{
    namespace
    {
        // The sine of the smallest angle between direction and up, about 0.06 degrees. Any closer, and their cross
        // product is too short to give a reliable right axis.
        constexpr auto MINIMUM_SINE    = 0.001f;

        // The way a view with no direction looks.
        constexpr core::vec3 DEFAULT_FORWARD { 0.0f, 0.0f, -1.0f };
        constexpr core::vec3 X_AXIS          { 1.0f, 0.0f, 0.0f };
        constexpr core::vec3 Z_AXIS          { 0.0f, 0.0f, 1.0f };
    }

    view_axes view_axes::looking(const core::vec3& direction, const core::vec3& up)
    {
        assert(up.length() > 0.0f && "a view needs a way up");

        const auto forward = direction.length() > 0.0f ? direction.normalized() : DEFAULT_FORWARD;

        auto side = cross(forward, up);

        if (side.length() <= MINIMUM_SINE * up.length())
        {
            // An axis at right angles to up, always the same one. Crossing up with x gives it, or with z when up is
            // close to x.
            const auto axis   = std::abs(up.x) < 0.9f * up.length() ? X_AXIS : Z_AXIS;
            const auto across = cross(up, axis);

            // Turned around when looking up, so right is the same looking straight up as straight down.
            const auto stand_in = dot(forward, up) > 0.0f ? across * -1.0f : across;

            side = cross(forward, stand_in);
        }

        const auto right = side.normalized();

        return
        {
            .forward = forward,
            .right   = right,
            .up      = cross(right, forward)
        };
    }
}
