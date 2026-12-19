#pragma once

#include "vec3.hpp"

namespace math
{
    // The axes of a view: forward, the way it looks, and right and up across the screen. All three have length 1
    // and are at right angles to each other, as mat4::look_at and Camera need them.
    struct view_axes
    {
        // direction is the way the view looks and up the way that should be up on the screen. Neither needs length
        // 1. When direction is along up, looking straight up or down, there is no right to find from them, so an
        // axis at right angles to up stands in, as if the view had tilted up or down from looking along -z: for +y
        // that is -z looking down and +z looking up, so right is +x either way, as it is just short of the pole.
        // A zero direction, from an eye at its target, looks along -z.
        [[nodiscard]] static view_axes looking(const vec3& direction, const vec3& up);

        vec3 forward;
        vec3 right;
        vec3 up;
    };
}
