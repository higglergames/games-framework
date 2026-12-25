#pragma once

#include "core/vec3.hpp"

namespace math
{
    // The axes of a view: forward is the way it looks, and right and up go across the screen. All three have length 1
    // and are at right angles to each other.
    struct view_axes
    {
        // The axes of a view looking along direction, with up towards the top of the screen. Neither needs length 1,
        // but up can't be zero. A zero direction looks along -z.
        //
        // Looking straight along up, or straight away from it, any right would do. It is always the same one then: +x
        // when up is +y, as for a view that tilted there from looking along -z.
        [[nodiscard]] static view_axes looking(const core::vec3& direction, const core::vec3& up);

        core::vec3 forward;
        core::vec3 right;
        core::vec3 up;
    };
}
