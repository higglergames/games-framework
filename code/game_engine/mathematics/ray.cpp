#include "ray.hpp"

#include "math/constants.hpp"

namespace math
{
    core::vec3 ray::point_at(const float distance) const
    {
        return origin + direction * distance;
    }

    std::optional<float> ray::intersect_plane(const core::vec3& point, const core::vec3& normal) const
    {
        const auto facing = dot(direction, normal);

        if (std::abs(facing) < parallel_epsilon)
        {
            return std::nullopt;
        }

        const auto distance = dot(point - origin, normal) / facing;

        if (distance < 0.0f)
        {
            return std::nullopt;
        }

        return distance;
    }

    std::optional<float> ray::closest_on_line(const core::vec3& line_origin, const core::vec3& line_direction) const
    {
        // The two closest points are where the line between them is at right angles to both lines. Solving
        // that for both distances gives the formulas below.
        const core::vec3 between = origin - line_origin;

        const float ray_length_squared  = dot(direction, direction);
        const float line_length_squared = dot(line_direction, line_direction);
        const float alignment           = dot(direction, line_direction);

        const float determinant = ray_length_squared * line_length_squared - alignment * alignment;

        // Divided by both lengths squared, this is the sine of the angle between the lines, squared.
        if (determinant <= parallel_epsilon * ray_length_squared * line_length_squared)
        {
            return std::nullopt;
        }

        return (ray_length_squared * dot(line_direction, between) - alignment * dot(direction, between)) / determinant;
    }

    std::optional<float> ray::intersect_triangle(const core::vec3& a, const core::vec3& b, const core::vec3& c) const
    {
        // Moller and Trumbore's test: the crossing as a + (b - a) * u + (c - a) * v, inside when u and v are at
        // least 0 and add up to at most 1, found with Cramer's rule.
        const core::vec3 edge_b = b - a;
        const core::vec3 edge_c = c - a;

        const core::vec3  across      = cross(direction, edge_c);
        const float determinant = dot(edge_b, across);

        // Running along the triangle's plane, relative to the sizes involved, or a triangle with no area.
        const float scale = direction.length() * edge_b.length() * edge_c.length();

        if (!(std::abs(determinant) > scale * 1e-7f))
        {
            return std::nullopt;
        }

        const core::vec3  from_a = origin - a;
        const float u      = dot(from_a, across) / determinant;

        if (u < 0.0f || u > 1.0f)
        {
            return std::nullopt;
        }

        const core::vec3  up = cross(from_a, edge_b);
        const float v  = dot(direction, up) / determinant;

        if (v < 0.0f || u + v > 1.0f)
        {
            return std::nullopt;
        }

        const float distance = dot(edge_c, up) / determinant;

        if (distance < 0.0f)
        {
            return std::nullopt;
        }

        return distance;
    }

    float ray::distance_to_segment(const core::vec3& start, const core::vec3& end) const
    {
        const core::vec3  along    = end - start;
        const float length_squared = dot(along, along);

        // The closest point of the whole line, kept on the segment. A parallel line is as close everywhere, so
        // its start will do.
        const float on_segment = std::clamp(closest_on_line(start, along).value_or(0.0f), 0.0f, 1.0f);

        // The point of the ray closest to that, kept on the ray.
        const float on_ray = std::max(dot(start + along * on_segment - origin, direction) / dot(direction, direction), 0.0f);

        // Clamping the ray can move the closest point of the segment, so it is found again from the ray's point.
        const core::vec3  ray_point     = point_at(on_ray);
        const float final_segment = length_squared > 0.0f ? std::clamp(dot(ray_point - start, along) / length_squared, 0.0f, 1.0f) : 0.0f;

        return (ray_point - (start + along * final_segment)).length();
    }
}
