#pragma once

#include "mathematics/aabb.hpp"

// A named box around one object of a model, in the model's own space, used to find what a ray hits.
struct collision_box
{
    std::string name;
    math::aabb  bounds;
};
