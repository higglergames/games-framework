#pragma once

#include "material.hpp"
#include "core/rgb.hpp"

// How a model's own colors are changed when it is drawn, such as a winning piece turning yellow or a card fading
// out. The model itself stays as it is, so it can be drawn many times with different looks. { } changes nothing.
struct model_look
{
    // The surface with this look. Below an opacity of 1 it is see-through, even if the surface is solid.
    [[nodiscard]] material applied_to(const material& surface) const;

    // Blended over the surface's own color, in linear color. The highlight keeps its color.
    core::rgb tint { };

    // How much of the tint there is: 0 for none, 1 for only the tint.
    float tint_amount { };

    // Multiplies the color, tint included: 0 is black, 1 leaves it as it is, and more is brighter.
    float brightness { 1.0f };

    // Multiplies the highlight's color: 0 is matte, 1 leaves it as it is, and more is shinier.
    float highlight { 1.0f };

    // Multiplies the surface's opacity, from 0 for nothing to 1 as it is.
    float opacity { 1.0f };
};
