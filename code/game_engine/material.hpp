#pragma once

#include "core/colors.hpp"

// How a surface reflects light in the Blinn-Phong model.
struct material
{
    // Whether anything behind the surface shows through it, so it must be drawn after the solid surfaces.
    [[nodiscard]] bool is_see_through() const { return opacity < 1.0f; }

    core::rgb diffuse  { 0.8f, 0.8f, 0.8f };    // The surface's own color, reflected equally in every direction.
    core::rgb specular { core::colors::white };    // The color of the shiny highlight. Black turns the highlight off.

    float shininess { 32.0f };  // How tight the highlight is: low values give a wide, soft highlight, high values a small, sharp one.
    float opacity   { 1.0f };   // How much the surface covers what is behind it: 1 is solid, 0.5 lets half of it through.
};
