#include "aabb.hpp"

namespace math
{
    // Directions shorter than this along an axis count as parallel to it.
    constexpr auto AXIS_PARALLEL_EPSILON = 1e-8f;

    void aabb::include(const vec3& point)
    {
        minimum = { std::min(minimum.x, point.x), std::min(minimum.y, point.y), std::min(minimum.z, point.z) };
        maximum = { std::max(maximum.x, point.x), std::max(maximum.y, point.y), std::max(maximum.z, point.z) };
    }

    vec3 aabb::size() const
    {
        return maximum - minimum;
    }

    vec3 aabb::centre() const
    {
        return (minimum + maximum) * 0.5f;
    }

    aabb aabb::transformed(const mat4& matrix) const
    {
        // Corner i takes x from maximum if bit 0 of i is set, y if bit 1 is, and z if bit 2 is.
        const auto first = matrix.transform_point(minimum);

        aabb result { .minimum = first, .maximum = first };

        for (auto corner = 1; corner < 8; ++corner)
        {
            const vec3 point
            {
                (corner & 1) != 0 ? maximum.x : minimum.x,
                (corner & 2) != 0 ? maximum.y : minimum.y,
                (corner & 4) != 0 ? maximum.z : minimum.z
            };

            result.include(matrix.transform_point(point));
        }

        return result;
    }

    std::optional<float> aabb::intersect(const ray& ray) const
    {
        const std::array origin    { ray.origin.x, ray.origin.y, ray.origin.z };
        const std::array direction { ray.direction.x, ray.direction.y, ray.direction.z };
        const std::array low       { minimum.x, minimum.y, minimum.z };
        const std::array high      { maximum.x, maximum.y, maximum.z };

        // A NaN or infinite ray would slip through the tests below, since std::max(0, NaN) is 0 and std::min(inf,
        // NaN) is inf, and hit every box at distance 0. Such a ray comes from a bug elsewhere, and hits nothing.

        if (const auto finite = [](const float value) { return std::isfinite(value); }; !std::ranges::all_of(origin, finite) ||
                                                                                        !std::ranges::all_of(direction, finite))
        {
            return std::nullopt;
        }

        // The slab method: the box is where the three slabs between its opposite sides overlap. The ray is
        // inside each slab between the distances where it crosses the slab's two sides, and inside the box
        // where all three of those ranges overlap.
        auto nearest  = 0.0f;
        auto farthest = std::numeric_limits<float>::infinity();

        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            // A ray parallel to a slab never crosses its sides, so it is either always inside it or never.
            if (std::abs(direction[axis]) < AXIS_PARALLEL_EPSILON)
            {
                if (origin[axis] < low[axis] || origin[axis] > high[axis])
                {
                    return std::nullopt;
                }

                continue;
            }

            auto enter =  (low[axis] - origin[axis]) / direction[axis];
            auto leave = (high[axis] - origin[axis]) / direction[axis];

            // Going towards -axis, the ray crosses the high side first.
            if (enter > leave)
            {
                std::swap(enter, leave);
            }

            nearest  = std::max(nearest, enter);
            farthest = std::min(farthest, leave);

            if (nearest > farthest)
            {
                return std::nullopt;
            }
        }

        return nearest;
    }
}
