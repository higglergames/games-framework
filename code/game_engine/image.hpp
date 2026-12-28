#pragma once

#include "rgba8.hpp"

// Their bytes are given to OpenGL, and written to files, as they are.
static_assert(sizeof(rgba8) == 4);

// An image in memory, with 8-bit red, green, blue and alpha for each pixel, row by row from the top. Images read from
// files without alpha have it too, at 255.
class Image
{
public:
    // pixels holds width x height pixels. Throws if it holds a different number, or if the image has no pixels.
    Image(int width, int height, std::vector<rgba8> pixels);

    [[nodiscard]] int                     width() const;
    [[nodiscard]] int                    height() const;
    [[nodiscard]] std::span<const rgba8> pixels() const;

private:
    int                m_width  { };
    int                m_height { };
    std::vector<rgba8> m_pixels;
};
