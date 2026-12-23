#pragma once

#include "mathematics/vec3.hpp"

// Where a camera is and what it looks at.
struct camera_pose
{
    math::vec3 position { };
    math::vec3 target   { };
};
