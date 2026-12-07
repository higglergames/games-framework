#pragma once

#include "mathematics/vec2.hpp"

// Fills outlines into an image of how much of each pixel they cover, from 0 to 255, with smooth edges.
//
// Each edge adds the exact area it marks out in every pixel it crosses, and a running sum along the rows then
// gives each pixel's coverage, as the font-rs rasterizer does. Overlapping outlines count once, like the
// non-zero rule, as long as they go the same way round, which fonts keep to.
//
// Points are in pixels from the image's top left corner, with y going down. Outlines must be closed, and they
// are kept inside the image.
class GlyphRasterizer
{
public:
    GlyphRasterizer(int width, int height);

    void add_line(const math::vec2& from, const math::vec2& to);

    // A quadratic Bezier curve, split into enough lines to look smooth at this size.
    void add_curve(const math::vec2& start, const math::vec2& control, const math::vec2& end);

    // width x height bytes, row by row from the top.
    [[nodiscard]] std::vector<std::byte> coverage() const;

private:
    // A point moved inside the image, if it was outside.
    [[nodiscard]] math::vec2 inside(const math::vec2& point) const;

    int m_width  { };
    int m_height { };

    // How much each pixel's coverage differs from the pixel before it. One extra value past the end, which a
    // line along the right edge can add to.
    std::vector<float> m_differences;
};
