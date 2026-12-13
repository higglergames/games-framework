#pragma once

#include "core/constants.hpp"

namespace math
{
    // TODO move this inside a functions.hpp in the math module
    // A full turn is 360 degrees or 2 pi radians, so one degree is pi / 180 radians.
    [[nodiscard]] constexpr float degrees_to_radians(const float degrees)
    {
        return degrees * core::pi / 180.0f;
    }

    [[nodiscard]] constexpr float radians_to_degrees(const float radians)
    {
        return radians * 180.0f / core::pi;
    }
}
