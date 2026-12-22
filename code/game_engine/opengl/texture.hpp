#pragma once

#include "graphics/opengl/texture.hpp"

class Texture final : public graphics::opengl::Object
{
public:
    struct settings
    {
        graphics::opengl::GLsize width  { 1 };
        graphics::opengl::GLsize height { 1 };

        graphics::opengl::texture_format format { graphics::opengl::texture_format::srgb8_alpha8 };

        bool mipmaps { };
    };

    void create() noexcept override
    {
        // TODO this needs to come from a member - maybe some member from the Object (extra, info, meta, something)
        graphics::opengl::glCreateTextures(graphics::opengl::GL_TEXTURE_2D, 1, &_handle);
    }

    void destroy() const noexcept override
    {
        graphics::opengl::glDeleteTextures(1, &_handle);
    }

    // Gives it its size and format, which can't change afterwards, so call it once. Its texels are undefined until
    // something is drawn into it or update() fills it. Throws if a side is 0 or less, or longer than the graphics
    // driver allows, which is at least 16384.
    void allocate(const settings& settings);

    // Replaces every pixel. pixels holds width x height pixels, row by row. OpenGL takes
    // the first row as the bottom one, at v = 0, but every caller passes an image top row first, so v = 0 is the
    // image's top and v grows down it, like y does on the screen. Each pixel is 1 byte (red) for r8, 3 (red,
    // green, blue) for the rgb formats and 4 (red, green, blue, alpha) for the rgba ones, with no padding
    // between rows. Throws if it holds a different number of bytes, or if the format isn't one of those 8-bit
    // formats.
    void update(std::span<const std::byte> pixels);

    // Makes the texture available to the shaders' samplers that use this unit, as in layout(binding = unit).
    // Bind a TextureSampler to the same unit to set how it is read.
    void bind(graphics::opengl::GLuint unit) const;

    [[nodiscard]] graphics::opengl::GLsize          width() const;
    [[nodiscard]] graphics::opengl::GLsize         height() const;
    [[nodiscard]] graphics::opengl::texture_format format() const;

    [[nodiscard]] bool has_mipmaps() const;

private:
    settings m_settings { };
};
