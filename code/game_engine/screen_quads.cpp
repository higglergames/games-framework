#include "screen_quads.hpp"

std::vector<std::uint32_t> ScreenQuads::indices(const std::size_t quads)
{
    std::vector<std::uint32_t> result;

    result.reserve(quads * INDICES_PER_QUAD);

    for (std::size_t quad = 0; quad < quads; ++quad)
    {
        const auto first = static_cast<std::uint32_t>(quad * VERTICES_PER_QUAD);

        // Top left, top right, bottom right, then bottom right, bottom left, top left.
        result.insert(result.end(), { first, first + 1, first + 2, first + 2, first + 3, first });
    }

    return result;
}

math::mat4 ScreenQuads::projection(const int width, const int height)
{
    return math::mat4::orthographic(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, -1.0f, 1.0f);
}
