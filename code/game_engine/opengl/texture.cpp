#include "texture.hpp"

#include "graphics/opengl/context.hpp"

namespace
{
    // How update() takes the pixels of a format.
    struct pixel_layout
    {
        graphics::opengl::GLenum format { };
        std::size_t     bytes_per_pixel { };
    };

    // Nothing for the formats update() doesn't fill, which are filled by drawing into them instead.
    [[nodiscard]] std::optional<pixel_layout> pixel_layout_of(const TextureFormat format)
    {
        switch (format)
        {
            case TextureFormat::R8:
                return pixel_layout { .format = graphics::opengl::GL_RED, .bytes_per_pixel = 1 };

            case TextureFormat::Rgb8:
            case TextureFormat::Srgb8:
                return pixel_layout { .format = graphics::opengl::GL_RGB, .bytes_per_pixel = 3 };

            case TextureFormat::Rgba8:
            case TextureFormat::Srgb8Alpha8:
                return pixel_layout { .format = graphics::opengl::GL_RGBA, .bytes_per_pixel = 4 };

            default:
                return std::nullopt;
        }
    }
}

Texture::Texture(const OpenGLFunctions& opengl, const settings& settings)
    : OpenGLObject(opengl)
    , m_settings(settings)
{
    if (id() == 0)
    {
        throw std::runtime_error("Failed to create texture");
    }

    if (m_settings.width <= 0 || m_settings.height <= 0)
    {
        throw std::runtime_error(std::format("A texture can't be {} x {}", m_settings.width, m_settings.height));
    }

    graphics::opengl::GLint maximum_size = 0;
    graphics::opengl::Context::get_integer(graphics::opengl::context_state::max_texture_size, &maximum_size);

    // OpenGL would only report this as GL_INVALID_VALUE and leave the texture without storage.
    if (m_settings.width > maximum_size || m_settings.height > maximum_size)
    {
        throw std::runtime_error(std::format("A texture can't be {} x {}: the graphics driver allows up to {} on a side", m_settings.width, m_settings.height, maximum_size));
    }

    // Halving the larger side until it reaches 1 takes as many steps as it has binary digits.
    const auto largest_side = static_cast<unsigned int>(std::max(m_settings.width, m_settings.height));
    const auto levels       = m_settings.mipmaps ? static_cast<graphics::opengl::GLsize>(std::bit_width(largest_side)) : 1;

    // The size and format are fixed from here on, which lets the driver check and lay out the texture once.
    opengl.texture_storage_2d(id(), levels, std::to_underlying(m_settings.format), m_settings.width, m_settings.height);
}

Texture::Texture(const OpenGLFunctions& opengl, const settings& settings, const std::span<const std::byte> pixels)
    : Texture(opengl, settings)
{
    update(pixels);
}

void Texture::update(const std::span<const std::byte> pixels)
{
    const std::optional<pixel_layout> layout = pixel_layout_of(m_settings.format);

    if (!layout)
    {
        throw std::runtime_error("Only 8-bit R, Rgb and Rgba textures can be filled with pixels");
    }

    const std::size_t expected = static_cast<std::size_t>(m_settings.width) * static_cast<std::size_t>(m_settings.height) * layout->bytes_per_pixel;

    if (pixels.size() != expected)
    {
        throw std::runtime_error(std::format("A {} x {} texture needs {} bytes of pixels, not {}", m_settings.width, m_settings.height, expected, pixels.size()));
    }

    if (layout->bytes_per_pixel == 4)
    {
        // Rows of 4-byte pixels always start on a multiple of 4 bytes, as OpenGL expects by default.
        opengl().texture_sub_image_2d(id(), 0, 0, 0, m_settings.width, m_settings.height, layout->format, graphics::opengl::GL_UNSIGNED_BYTE, pixels.data());
    }
    else
    {
        // Rows of 1 or 3-byte pixels often don't, for example 5 pixels make 15 bytes, so the rows are read
        // packed together instead. It is a global setting, so it is put back afterwards.
        opengl().pixel_store_i(graphics::opengl::GL_UNPACK_ALIGNMENT, 1);
        opengl().texture_sub_image_2d(id(), 0, 0, 0, m_settings.width, m_settings.height, layout->format, graphics::opengl::GL_UNSIGNED_BYTE, pixels.data());
        opengl().pixel_store_i(graphics::opengl::GL_UNPACK_ALIGNMENT, 4);
    }

    if (m_settings.mipmaps)
    {
        opengl().generate_texture_mipmap(id());
    }
}

void Texture::bind(const graphics::opengl::GLuint unit) const
{
    opengl().bind_texture_unit(unit, id());
}

graphics::opengl::GLsize Texture::width() const
{
    return m_settings.width;
}

graphics::opengl::GLsize Texture::height() const
{
    return m_settings.height;
}

TextureFormat Texture::format() const
{
    return m_settings.format;
}

bool Texture::has_mipmaps() const
{
    return m_settings.mipmaps;
}

graphics::opengl::GLuint Texture::create(const OpenGLFunctions& opengl)
{
    graphics::opengl::GLuint id = 0;
    opengl.create_textures(graphics::opengl::GL_TEXTURE_2D, 1, &id);

    return id;
}

void Texture::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_textures(1, &id);
}
