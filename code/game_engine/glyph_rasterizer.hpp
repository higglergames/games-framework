#pragma once

#include "core/vec2.hpp"

class Fingerprint;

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
    // Throws if the image has no pixels, or a negative size.
    GlyphRasterizer(int width, int height);

    void add_line(const core::vec2& from, const core::vec2& to);

    // A quadratic Bezier curve, split into enough lines to look smooth at this size.
    void add_curve(const core::vec2& start, const core::vec2& control, const core::vec2& end);

    // width x height bytes, row by row from the top.
    [[nodiscard]] std::vector<std::byte> coverage() const;

    // Adds the settings that shape the coverage, such as how finely curves are split, so a cache of glyphs is
    // made again when they change.
    static void add_settings(Fingerprint& fingerprint);

private:
    // The image's pixels, checked before the differences are sized from them, so a negative size throws a
    // runtime_error rather than a length_error or bad_alloc.
    [[nodiscard]] static std::size_t pixel_count(int width, int height);

    // A point moved inside the image, if it was outside.
    [[nodiscard]] core::vec2 inside(const core::vec2& point) const;

    int m_width  { };
    int m_height { };

    // How much each pixel's coverage differs from the pixel before it. One extra value past the end, which a
    // line along the right edge can add to.
    std::vector<float> m_differences;
};
