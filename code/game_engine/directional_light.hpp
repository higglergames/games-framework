#pragma once

#include "core/colors.hpp"
#include "core/vec3.hpp"
#include "math/directions.hpp"

// Light that comes from far away, like the sun: every ray goes in the same direction, and it has no position.
struct directional_light
{
    // The way the light travels, from the light towards the scene. It doesn't need to be length 1.
    core::vec3 direction { math::directions::down };
    core::rgb color      { core::colors::white };

    // Scales the color.
    float intensity { 1.0f };

    // How much of the light reaches surfaces facing away from it, so they are not completely black.
    float ambient { 0.1f };
};
