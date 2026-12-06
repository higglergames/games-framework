#pragma once

#include "mathematics/rgb.hpp"

// How a surface reflects light in the Blinn-Phong model.
struct material
{
    // The surface's own color, reflected equally in every direction.
    math::rgb diffuse { 0.8f, 0.8f, 0.8f };

    // The color of the shiny highlight. Black turns the highlight off.
    math::rgb specular { 1.0f, 1.0f, 1.0f };

    // How tight the highlight is: low values give a wide, soft highlight, high values a small, sharp one.
    float shininess { 32.0f };
};
