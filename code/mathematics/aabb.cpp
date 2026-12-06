#include "aabb.hpp"

namespace math
{
    // Directions shorter than this along an axis count as parallel to it.
    constexpr float PARALLEL_EPSILON = 1e-8f;

    void aabb::include(const vec3& point)
    {
        minimum = { std::min(minimum.x, point.x), std::min(minimum.y, point.y), std::min(minimum.z, point.z) };
        maximum = { std::max(maximum.x, point.x), std::max(maximum.y, point.y), std::max(maximum.z, point.z) };
    }

    vec3 aabb::size() const
    {
        return maximum - minimum;
    }

    std::optional<float> aabb::intersect(const ray& ray) const
    {
        const std::array origin    { ray.origin.x, ray.origin.y, ray.origin.z };
        const std::array direction { ray.direction.x, ray.direction.y, ray.direction.z };
        const std::array low       { minimum.x, minimum.y, minimum.z };
        const std::array high      { maximum.x, maximum.y, maximum.z };

        // The slab method: the box is where the three slabs between its opposite sides overlap. The ray is
        // inside each slab between the distances where it crosses the slab's two sides, and inside the box
        // where all three of those ranges overlap.
        float nearest  = 0.0f;
        float farthest = std::numeric_limits<float>::infinity();

        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            // A ray parallel to a slab never crosses its sides, so it is either always inside it or never.
            if (std::abs(direction[axis]) < PARALLEL_EPSILON)
            {
                if (origin[axis] < low[axis] || origin[axis] > high[axis])
                {
                    return std::nullopt;
                }

                continue;
            }

            float enter = (low[axis] - origin[axis]) / direction[axis];
            float leave = (high[axis] - origin[axis]) / direction[axis];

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
