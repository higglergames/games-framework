#pragma once

#include "core/constants.hpp"

namespace math
{
    // TODO move this inside a functions.hpp in the math module
    [[nodiscard]] constexpr float degrees_to_radians(const float degrees)
    {
        return degrees * core::pi / 180.0f;
    }

    [[nodiscard]] constexpr float radians_to_degrees(const float radians)
    {
        return radians * 180.0f / core::pi;
    }
}
