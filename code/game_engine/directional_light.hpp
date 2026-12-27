#pragma once

#include "math/colors.hpp"
#include "math/directions.hpp"

struct directional_light
{
    // The way the light travels, from the light towards the scene. It doesn't need to be length 1.
    core::vec3 direction { math::directions::down };
    core::rgb  color     { math::colors::white };

    float intensity { 1.0f }; // Scales the color.
    float ambient   { 0.1f }; // How much of the light reaches surfaces facing away from it, so they are not completely black.
};
