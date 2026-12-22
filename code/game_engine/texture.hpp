#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"

// TODO move this into the graphics module
// How the texture stores each texel.
enum class TextureFormat : graphics::opengl::GLenum
{
    // 8-bit red only, used as it is. For one channel masks, such as how much of each pixel a font glyph covers.
    R8              = graphics::opengl::GL_R8,

    // 8-bit red, green and blue, with or without alpha, used as they are. For data such as normal maps, masks
    // or roughness. The Rgb formats are for images without transparency, such as most model textures. Their
    // pixels are 3 bytes instead of 4, which makes the files and the pixel data smaller, though many GPUs still
    // store them with 4.
    Rgb8            = graphics::opengl::GL_RGB8,
    Rgba8           = graphics::opengl::GL_RGBA8,

    // Like Rgb8 and Rgba8, but the color channels are in sRGB, like most images, and turned into linear color
    // when the shaders sample them, so lighting works in linear color. Alpha stays linear.
    Srgb8           = graphics::opengl::GL_SRGB8,
    Srgb8Alpha8     = graphics::opengl::GL_SRGB8_ALPHA8,

    // 16-bit floats for red, green, blue and alpha. For colors brighter than 1 that are drawn into a
    // Framebuffer, such as a scene lit in HDR before tone mapping.
    Rgba16F         = graphics::opengl::GL_RGBA16F,

    // Depth only, for a Framebuffer's depth that shaders read later, such as a shadow map.
    Depth24         = graphics::opengl::GL_DEPTH_COMPONENT24,
    Depth32F        = graphics::opengl::GL_DEPTH_COMPONENT32F,

    // Depth with an 8-bit stencil.
    Depth24Stencil8 = graphics::opengl::GL_DEPTH24_STENCIL8
};

// A 2D OpenGL texture. Either filled with pixels on creation, or left empty to be drawn into as part of a
// Framebuffer. How the shaders filter and wrap it comes from a TextureSampler bound to the same unit.
class Texture : public OpenGLObject<Texture>
{
public:
    struct settings
    {
        graphics::opengl::GLsize width  { 1 };
        graphics::opengl::GLsize height { 1 };

        TextureFormat format { TextureFormat::Srgb8Alpha8 };

        // Smaller copies of the texture, each half the size of the one before, down to 1 x 1. They keep the
        // texture from shimmering when it is drawn small or far away, for a third more memory. Turn them off for a
        // texture a Framebuffer draws into.
        bool mipmaps { true };
    };

    // An empty texture, with undefined texels until something is drawn into it or update() fills it. Throws if a
    // side is 0 or less, or longer than the graphics driver allows, which is at least 16384.
    Texture(const OpenGLFunctions& opengl, const settings& settings);

    // A texture filled with pixels. See update() for how they are laid out.
    Texture(const OpenGLFunctions& opengl, const settings& settings, std::span<const std::byte> pixels);

    // Replaces every pixel and remakes the mipmaps. pixels holds width x height pixels, row by row. OpenGL takes
    // the first row as the bottom one, at v = 0, but every caller passes an image top row first, so v = 0 is the
    // image's top and v grows down it, like y does on the screen. Each pixel is 1 byte (red) for R8, 3 (red,
    // green, blue) for the Rgb formats and 4 (red, green, blue, alpha) for the Rgba ones, with no padding
    // between rows. Throws if it holds a different number of bytes, or if the format isn't one of those 8-bit
    // formats.
    void update(std::span<const std::byte> pixels);

    // Makes the texture available to the shaders' samplers that use this unit, as in layout(binding = unit).
    // Bind a TextureSampler to the same unit to set how it is read.
    void bind(graphics::opengl::GLuint unit) const;

    [[nodiscard]] graphics::opengl::GLsize  width() const;
    [[nodiscard]] graphics::opengl::GLsize height() const;
    [[nodiscard]] TextureFormat            format() const;

    // Whether it was made with mipmaps.
    [[nodiscard]] bool has_mipmaps() const;

private:
    friend class OpenGLObject<Texture>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);

    settings m_settings;
};
