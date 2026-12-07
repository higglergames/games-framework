#pragma once

namespace math
{
    // Taken from the standard library, so the value is rounded correctly for a float.
    constexpr float PI = std::numbers::pi_v<float>;

    // A full turn is 360 degrees or 2 pi radians, so one degree is pi / 180 radians.
    [[nodiscard]] constexpr float degrees_to_radians(const float degrees)
    {
        return degrees * PI / 180.0f;
    }

    [[nodiscard]] constexpr float radians_to_degrees(const float radians)
    {
        return radians * 180.0f / PI;
    }
}
