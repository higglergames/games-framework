#pragma once

#include "mathematics/rgb.hpp"
#include "mathematics/vec3.hpp"

// Light that comes from far away, like the sun: every ray goes in the same direction, and it has no position.
struct directional_light
{
    // The way the light travels, from the light towards the scene. It doesn't need to be length 1.
    math::vec3 direction { 0.0f, -1.0f, 0.0f };

    math::rgb color { 1.0f, 1.0f, 1.0f };

    // Scales the color.
    float intensity { 1.0f };

    // How much of the light reaches surfaces facing away from it, so they are not completely black.
    float ambient { 0.1f };
};
