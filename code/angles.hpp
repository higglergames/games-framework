#pragma once

// A full turn is 360 degrees or 2 pi radians, so one degree is pi / 180 radians.
[[nodiscard]] constexpr float degrees_to_radians(const float degrees)
{
    return degrees * std::numbers::pi_v<float> / 180.0f;
}
