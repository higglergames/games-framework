#pragma once

#include "collision_box.hpp"

// The collision box a ray hit, and how far along the ray it was hit.
struct ray_hit
{
    const collision_box* box      { };
    float                distance { };
};
