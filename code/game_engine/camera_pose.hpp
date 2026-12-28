#pragma once

#include "core/vec3.hpp"

// Where a camera is and what it looks at.
struct camera_pose
{
    core::vec3 position { };
    core::vec3 target   { };
};
