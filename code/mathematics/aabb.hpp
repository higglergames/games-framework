#pragma once

#include "ray.hpp"
#include "vec3.hpp"

namespace math
{
    // An axis-aligned bounding box: a box with its sides along the x, y and z axes, from its smallest corner to
    // its largest.
    struct aabb
    {
        // Grows the box just enough to hold point.
        void include(const vec3& point);

        [[nodiscard]] vec3 size() const;

        // How far along the ray it first touches the box, in lengths of the ray's direction. 0 if the ray
        // starts inside the box, and nothing if it misses.
        [[nodiscard]] std::optional<float> intersect(const ray& ray) const;

        vec3 minimum;
        vec3 maximum;
    };
}
