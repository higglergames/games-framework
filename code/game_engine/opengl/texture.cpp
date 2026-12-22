#include "texture.hpp"

#include "graphics/opengl/context.hpp"
#include "graphics/opengl/pipeline.hpp"

namespace
{
    // How update() takes the pixels of a format.
    struct pixel_layout
    {
        graphics::opengl::GLenum format { };
        std::size_t     bytes_per_pixel { };
    };

    // Nothing for the formats update() doesn't fill, which are filled by drawing into them instead.
    [[nodiscard]] std::optional<pixel_layout> pixel_layout_of(const graphics::opengl::texture_format format)
    {
        switch (format)
        {
            case graphics::opengl::texture_format::r8:
                return pixel_layout { .format = graphics::opengl::GL_RED, .bytes_per_pixel = 1 };

            case graphics::opengl::texture_format::rgb8:
            case graphics::opengl::texture_format::srgb8:
                return pixel_layout { .format = graphics::opengl::GL_RGB, .bytes_per_pixel = 3 };

            case graphics::opengl::texture_format::rgba8:
            case graphics::opengl::texture_format::srgb8_alpha8:
                return pixel_layout { .format = graphics::opengl::GL_RGBA, .bytes_per_pixel = 4 };

            default:
                return std::nullopt;
        }
    }
}

void Texture::allocate(const settings& settings)
{
    if (settings.width <= 0 || settings.height <= 0)
    {
        throw std::runtime_error(std::format("A texture can't be {} x {}", settings.width, settings.height));
    }

    // TODO we need to cache this somewhere to not call it everytime on each texture
    graphics::opengl::GLint maximum_size = 0;
    graphics::opengl::Context::get_integer(graphics::opengl::context_state::max_texture_size, &maximum_size);

    // OpenGL would only report this as GL_INVALID_VALUE and leave the texture without storage.
    if (settings.width > maximum_size || settings.height > maximum_size)
    {
        throw std::runtime_error(std::format("A texture can't be {} x {}: the graphics driver allows up to {} on a side", settings.width, settings.height, maximum_size));
    }

    // TODO when we are having mipmaps computed from a file, lets use them
    assert(!settings.mipmaps && "nothing fills the mipmaps yet");

    // Halving the larger side until it reaches 1 takes as many steps as it has binary digits.
    const auto largest_side = static_cast<unsigned int>(std::max(settings.width, settings.height));
    const auto levels       = settings.mipmaps ? std::bit_width(largest_side) : 1;

    // The size and format are fixed from here on, which lets the driver check and lay out the texture once.
    graphics::opengl::glTextureStorage2D(_handle, levels, std::to_underlying(settings.format), settings.width, settings.height);

    m_settings = settings;
}

void Texture::update(const std::span<const std::byte> pixels)
{
    const std::optional<pixel_layout> layout = pixel_layout_of(m_settings.format);

    if (!layout)
    {
        throw std::runtime_error("Only 8-bit r, rgb and rgba textures can be filled with pixels");
    }

    const std::size_t expected = static_cast<std::size_t>(m_settings.width) * static_cast<std::size_t>(m_settings.height) * layout->bytes_per_pixel;

    if (pixels.size() != expected)
    {
        throw std::runtime_error(std::format("A {} x {} texture needs {} bytes of pixels, not {}", m_settings.width, m_settings.height, expected, pixels.size()));
    }

    // TODO when we are having mipmaps computed from a file, lets use them

    if (layout->bytes_per_pixel == 4)
    {
        graphics::opengl::glTextureSubImage2D(_handle, 0, 0, 0, m_settings.width, m_settings.height, layout->format, graphics::opengl::GL_UNSIGNED_BYTE, pixels.data());
    }
    else
    {
        graphics::opengl::Pipeline::pixel_store(graphics::opengl::pixel_store_option::unpack_alignment, 1);
        graphics::opengl::glTextureSubImage2D(_handle, 0, 0, 0, m_settings.width, m_settings.height, layout->format, graphics::opengl::GL_UNSIGNED_BYTE, pixels.data());
        graphics::opengl::Pipeline::pixel_store(graphics::opengl::pixel_store_option::unpack_alignment, 4);
    }
}

void Texture::bind(const graphics::opengl::GLuint unit) const
{
    graphics::opengl::glBindTextureUnit(unit, _handle);
}

graphics::opengl::GLsize Texture::width() const
{
    return m_settings.width;
}

graphics::opengl::GLsize Texture::height() const
{
    return m_settings.height;
}

graphics::opengl::texture_format Texture::format() const
{
    return m_settings.format;
}

bool Texture::has_mipmaps() const
{
    return m_settings.mipmaps;
}
