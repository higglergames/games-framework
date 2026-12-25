#pragma once

#include "core/vec3.hpp"

namespace math
{
    // TODO the plain structure needs to be moved into the physics module
    // A half line that starts at origin and goes on forever along direction. A point on it is
    // origin + direction * distance, for any distance of 0 or more.
    struct ray
    {
        [[nodiscard]] core::vec3 point_at(float distance) const;

        // TODO add a structure for the plane?
        // How far along the ray it crosses the plane through point that faces normal. Nothing if the ray runs
        // along the plane, or the plane is behind the ray's origin.
        [[nodiscard]] std::optional<float> intersect_plane(const core::vec3& point, const core::vec3& normal) const;

        // Where the line through line_origin along line_direction comes closest to the ray, in lengths of
        // line_direction from line_origin. The whole line counts, even the part behind the ray's origin.
        // Nothing if they are parallel.
        [[nodiscard]] std::optional<float> closest_on_line(const core::vec3& line_origin, const core::vec3& line_direction) const;

        // How far along the ray it crosses the triangle with corners a, b and c, from either side. Nothing if it
        // misses, runs along it, or the triangle is behind the ray's origin.
        [[nodiscard]] std::optional<float> intersect_triangle(const core::vec3& a, const core::vec3& b, const core::vec3& c) const;

        // How close the ray comes to the line segment from start to end.
        [[nodiscard]] float distance_to_segment(const core::vec3& start, const core::vec3& end) const;

        core::vec3 origin;
        core::vec3 direction;
    };
}
