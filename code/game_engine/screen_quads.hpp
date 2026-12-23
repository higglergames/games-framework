#pragma once

#include "mathematics/mat4.hpp"

// What the 2D renderers share: their quads, each 4 corners drawn as two triangles, and their projection from
// window pixels to the screen.
class ScreenQuads
{
public:
    // Only static functions and constants: there is nothing to create.
    ScreenQuads() = delete;

    // A quad's corners, as vertices, and its two triangles, as indices.
    static constexpr std::size_t VERTICES_PER_QUAD = 4;
    static constexpr std::size_t INDICES_PER_QUAD  = 6;

    // The two triangles of every quad, which never change, for the corners given top left, top right, bottom
    // right, then bottom left.
    [[nodiscard]] static std::vector<std::uint32_t> indices(std::size_t quads);

    // From pixels from the window's top left corner, so y = 0 is the top edge and y = height the bottom one. In
    // interface pixels, width and height are the window's size divided by the interface scale, and can be fractions.
    [[nodiscard]] static math::mat4 projection(float width, float height);
};
