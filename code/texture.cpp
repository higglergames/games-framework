#include "texture.hpp"

Texture::Texture(const OpenGLFunctions& opengl, const settings& settings, const std::span<const std::byte> pixels)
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

    // Halving the larger side until it reaches 1 takes as many steps as it has binary digits.
    const auto largest_side = static_cast<unsigned int>(std::max(m_settings.width, m_settings.height));
    const auto levels       = m_settings.mipmaps ? static_cast<GLsizei>(std::bit_width(largest_side)) : 1;

    // The size and format are fixed from here on, which lets the driver check and lay out the texture once.
    opengl.texture_storage_2d(id(), levels, static_cast<GLenum>(m_settings.format), m_settings.width, m_settings.height);

    update(pixels);
}

void Texture::update(const std::span<const std::byte> pixels) const
{
    const std::size_t bytes_per_pixel = has_alpha() ? 4 : 3;
    const std::size_t expected        = static_cast<std::size_t>(m_settings.width) * static_cast<std::size_t>(m_settings.height) * bytes_per_pixel;

    if (pixels.size() != expected)
    {
        throw std::runtime_error(std::format("A {} x {} texture needs {} bytes of pixels, not {}", m_settings.width, m_settings.height, expected, pixels.size()));
    }

    if (has_alpha())
    {
        // Rows of 4-byte pixels always start on a multiple of 4 bytes, as OpenGL expects by default.
        opengl().texture_sub_image_2d(id(), 0, 0, 0, m_settings.width, m_settings.height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    }
    else
    {
        // Rows of 3-byte pixels often don't, for example 5 pixels make 15 bytes, so the rows are read packed
        // together instead. It is a global setting, so it is put back afterwards.
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        opengl().texture_sub_image_2d(id(), 0, 0, 0, m_settings.width, m_settings.height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    }

    if (m_settings.mipmaps)
    {
        opengl().generate_texture_mipmap(id());
    }
}

void Texture::bind(const GLuint unit) const
{
    opengl().bind_texture_unit(unit, id());
}

GLsizei Texture::width() const
{
    return m_settings.width;
}

GLsizei Texture::height() const
{
    return m_settings.height;
}

bool Texture::has_alpha() const
{
    return m_settings.format == TextureFormat::Rgba8 || m_settings.format == TextureFormat::Srgb8Alpha8;
}

GLuint Texture::create(const OpenGLFunctions& opengl)
{
    GLuint id = 0;
    opengl.create_textures(GL_TEXTURE_2D, 1, &id);

    return id;
}

void Texture::destroy(const OpenGLFunctions& opengl, const GLuint id)
{
    glDeleteTextures(1, &id);
}
