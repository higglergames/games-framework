#include "ray.hpp"

namespace math
{
    // Lines this close to parallel (the sine of the angle between them, squared) count as parallel.
    constexpr float PARALLEL_EPSILON = 1e-8f;

    vec3 ray::point_at(const float distance) const
    {
        return origin + direction * distance;
    }

    std::optional<float> ray::intersect_plane(const vec3& point, const vec3& normal) const
    {
        const float facing = vec3::dot(direction, normal);

        if (std::abs(facing) < PARALLEL_EPSILON)
        {
            return std::nullopt;
        }

        const float distance = vec3::dot(point - origin, normal) / facing;

        if (distance < 0.0f)
        {
            return std::nullopt;
        }

        return distance;
    }

    std::optional<float> ray::intersect_triangle(const vec3& a, const vec3& b, const vec3& c) const
    {
        // Moller and Trumbore's test: the crossing as a + (b - a) * u + (c - a) * v, inside when u and v are at
        // least 0 and add up to at most 1, found with Cramer's rule.
        const vec3 edge_b = b - a;
        const vec3 edge_c = c - a;

        const vec3  across      = vec3::cross(direction, edge_c);
        const float determinant = vec3::dot(edge_b, across);

        // Running along the triangle's plane, relative to the sizes involved, or a triangle with no area.
        const float scale = direction.length() * edge_b.length() * edge_c.length();

        if (!(std::abs(determinant) > scale * 1e-7f))
        {
            return std::nullopt;
        }

        const vec3  from_a = origin - a;
        const float u      = vec3::dot(from_a, across) / determinant;

        if (u < 0.0f || u > 1.0f)
        {
            return std::nullopt;
        }

        const vec3  up = vec3::cross(from_a, edge_b);
        const float v  = vec3::dot(direction, up) / determinant;

        if (v < 0.0f || u + v > 1.0f)
        {
            return std::nullopt;
        }

        const float distance = vec3::dot(edge_c, up) / determinant;

        if (distance < 0.0f)
        {
            return std::nullopt;
        }

        return distance;
    }

    std::optional<float> ray::closest_on_line(const vec3& line_origin, const vec3& line_direction) const
    {
        // The two closest points are where the line between them is at right angles to both lines. Solving
        // that for both distances gives the formulas below.
        const vec3 between = origin - line_origin;

        const float ray_length_squared  = vec3::dot(direction, direction);
        const float line_length_squared = vec3::dot(line_direction, line_direction);
        const float alignment           = vec3::dot(direction, line_direction);

        const float determinant = ray_length_squared * line_length_squared - alignment * alignment;

        if (determinant <= PARALLEL_EPSILON * ray_length_squared * line_length_squared)
        {
            return std::nullopt;
        }

        return (ray_length_squared * vec3::dot(line_direction, between) - alignment * vec3::dot(direction, between)) / determinant;
    }

    float ray::distance_to_segment(const vec3& start, const vec3& end) const
    {
        const vec3  along          = end - start;
        const float length_squared = vec3::dot(along, along);

        // The closest point of the whole line, kept on the segment. A parallel line is as close everywhere, so
        // its start will do.
        const float on_segment = std::clamp(closest_on_line(start, along).value_or(0.0f), 0.0f, 1.0f);

        // The point of the ray closest to that, kept on the ray.
        const float on_ray = std::max(vec3::dot(start + along * on_segment - origin, direction) / vec3::dot(direction, direction), 0.0f);

        // Clamping the ray can move the closest point of the segment, so it is found again from the ray's point.
        const vec3  ray_point     = point_at(on_ray);
        const float final_segment = length_squared > 0.0f ? std::clamp(vec3::dot(ray_point - start, along) / length_squared, 0.0f, 1.0f) : 0.0f;

        return (ray_point - (start + along * final_segment)).length();
    }
}
