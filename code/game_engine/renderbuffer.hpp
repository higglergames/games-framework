#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"
#include "texture.hpp"

// An image a Framebuffer draws into, which shaders can't read, unlike a Texture. It can be multisampled, for
// anti-aliasing: its samples are then averaged into one color per pixel by blitting it into a framebuffer that
// isn't multisampled. Also the usual choice for a depth buffer that is only needed while drawing.
class Renderbuffer : public OpenGLObject<Renderbuffer>
{
public:
    struct settings
    {
        graphics::opengl::GLsize width  { 1 };
        graphics::opengl::GLsize height { 1 };

        // How it stores each sample, in the formats a texture has. Every OpenGL driver draws into R8, Rgba8,
        // Srgb8Alpha8, Rgba16F and the depth formats. Rgb8 and Srgb8 are left to the driver.
        TextureFormat format { TextureFormat::Rgba8 };

        // Samples per pixel for multisample anti-aliasing. 1 turns it off. Every attachment of a framebuffer
        // needs the same number.
        graphics::opengl::GLsize samples { 1 };
    };

    // An image with undefined pixels until something is drawn into it. Throws if a side or the samples are 0 or
    // less, or more than the graphics driver allows, which is at least 16384 on a side and 4 samples.
    Renderbuffer(const OpenGLFunctions& opengl, const settings& settings);

    [[nodiscard]] graphics::opengl::GLsize            width() const;
    [[nodiscard]] graphics::opengl::GLsize            height() const;
    [[nodiscard]] TextureFormat            format() const;

private:
    friend class OpenGLObject<Renderbuffer>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);

    settings m_settings;
};
