#pragma once

#include "mat4.hpp"
#include "ray.hpp"
#include "core/vec3.hpp"

namespace math
{
    // TODO the plain aabb structure needs to be moved in the mathematics module
    // An axis-aligned bounding box: a box with its sides along the x, y and z axes, from its smallest corner to
    // its largest.
    struct aabb
    {
        // Grows the box just enough to hold point.
        void include(const core::vec3& point);

        [[nodiscard]] core::vec3   size() const;
        [[nodiscard]] core::vec3 centre() const;

        // The smallest box around this one once matrix has moved, rotated or scaled it. A rotated box needs a
        // larger box around it, since the result has its sides along the axes again.
        [[nodiscard]] aabb transformed(const mat4& matrix) const;

        // How far along the ray it first touches the box, in lengths of the ray's direction. 0 if the ray
        // starts inside the box, and nothing if it misses.
        [[nodiscard]] std::optional<float> intersect(const ray& ray) const;

        core::vec3 minimum;
        core::vec3 maximum;
    };
}
