#pragma once

#include "core/vec2.hpp"

// How the sprite and text renderers move, scale, turn and fade what is added to them, in interface pixels (see
// Control). { } leaves it all as it is.
struct interface_transform
{
    // Scales and turns around the point, which stays in place, and fades. The rotation is in radians, clockwise on
    // the screen.
    [[nodiscard]] static interface_transform around(const core::vec2& point, float scale, float rotation, float opacity);

    // Where it puts the point.
    [[nodiscard]] core::vec2 apply(const core::vec2& point) const;

    // The point it puts there, or nothing when it scales everything down to nothing.
    [[nodiscard]] std::optional<core::vec2> undo(const core::vec2& point) const;

    // This one, then the outer one, such as of a control in a panel, then of the panel.
    [[nodiscard]] interface_transform inside(const interface_transform& outer) const;

    // Whether it moves nothing, though it may fade.
    [[nodiscard]] bool keeps_place() const;

    // Where a step of one pixel to the right, and one down, go.
    core::vec2 across { 1.0f, 0.0f };
    core::vec2 down   { 0.0f, 1.0f };

    // Where the window's top left corner goes.
    core::vec2 offset { };

    // Multiplies the opacity of what is drawn, from 0 for nothing to 1 as it is.
    float opacity { 1.0f };
};
