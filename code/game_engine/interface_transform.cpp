#include "interface_transform.hpp"

#include "math/functions.hpp"

interface_transform interface_transform::around(const core::vec2& point, const float scale, const float rotation, const float opacity)
{
    const float cosine = math::cos(rotation) * scale;
    const float sine   = math::sin(rotation) * scale;

    // With y going down the screen, this turns clockwise.
    interface_transform result { .across = { cosine, sine }, .down = { -sine, cosine }, .opacity = opacity };

    result.offset = point - result.apply(point);

    return result;
}

core::vec2 interface_transform::apply(const core::vec2& point) const
{
    return across * point.x + down * point.y + offset;
}

std::optional<core::vec2> interface_transform::undo(const core::vec2& point) const
{
    const float area = across.x * down.y - across.y * down.x;

    if (area == 0.0f)
    {
        return std::nullopt;
    }

    const core::vec2 moved = point - offset;

    return core::vec2 { (moved.x * down.y - moved.y * down.x) / area, (moved.y * across.x - moved.x * across.y) / area };
}

interface_transform interface_transform::inside(const interface_transform& outer) const
{
    return
    {
        .across  = outer.across * across.x + outer.down * across.y,
        .down    = outer.across * down.x + outer.down * down.y,
        .offset  = outer.apply(offset),
        .opacity = opacity * outer.opacity
    };
}

bool interface_transform::keeps_place() const
{
    return across.x == 1.0f && across.y == 0.0f && down.x == 0.0f && down.y == 1.0f && offset.x == 0.0f && offset.y == 0.0f;
}
