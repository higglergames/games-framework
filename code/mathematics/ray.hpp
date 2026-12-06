#pragma once

#include "vec3.hpp"

namespace math
{
    // A half line that starts at origin and goes on forever along direction. A point on it is
    // origin + direction * distance, for any distance of 0 or more.
    struct ray
    {
        vec3 origin;
        vec3 direction;
    };
}
