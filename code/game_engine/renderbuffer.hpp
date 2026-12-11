#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"

// How the renderbuffer stores each sample. The same formats as TextureFormat, for those a Framebuffer draws into.
enum class RenderbufferFormat : GLenum
{
    Rgba8           = GL_RGBA8,
    Srgb8Alpha8     = GL_SRGB8_ALPHA8,
    Rgba16F         = GL_RGBA16F,
    Depth24         = GL_DEPTH_COMPONENT24,
    Depth32F        = GL_DEPTH_COMPONENT32F,
    Depth24Stencil8 = GL_DEPTH24_STENCIL8
};

// An image a Framebuffer draws into, which shaders can't read, unlike a Texture. It can be multisampled, for
// anti-aliasing: its samples are then averaged into one color per pixel by blitting it into a framebuffer that
// isn't multisampled. Also the usual choice for a depth buffer that is only needed while drawing.
class Renderbuffer : public OpenGLObject<Renderbuffer>
{
public:
    struct settings
    {
        GLsizei width  { 1 };
        GLsizei height { 1 };

        RenderbufferFormat format { RenderbufferFormat::Rgba8 };

        // Samples per pixel for multisample anti-aliasing. 1 turns it off. Every attachment of a framebuffer
        // needs the same number.
        GLsizei samples { 1 };
    };

    Renderbuffer(const OpenGLFunctions& opengl, const settings& settings);

    [[nodiscard]] GLsizei            width() const;
    [[nodiscard]] GLsizei            height() const;
    [[nodiscard]] RenderbufferFormat format() const;

private:
    friend class OpenGLObject<Renderbuffer>;

    [[nodiscard]] static GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, GLuint id);

    settings m_settings;
};
