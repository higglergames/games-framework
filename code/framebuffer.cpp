#include "framebuffer.hpp"

#include "commands.hpp"

namespace
{
    // Where an image of a given format is attached.
    enum class AttachmentKind
    {
        Color,
        Depth,
        DepthStencil
    };

    [[nodiscard]] AttachmentKind kind_of(const TextureFormat format)
    {
        switch (format)
        {
            case TextureFormat::Depth24:
            case TextureFormat::Depth32F:
                return AttachmentKind::Depth;

            case TextureFormat::Depth24Stencil8:
                return AttachmentKind::DepthStencil;

            default:
                return AttachmentKind::Color;
        }
    }

    [[nodiscard]] AttachmentKind kind_of(const RenderbufferFormat format)
    {
        switch (format)
        {
            case RenderbufferFormat::Depth24:
            case RenderbufferFormat::Depth32F:
                return AttachmentKind::Depth;

            case RenderbufferFormat::Depth24Stencil8:
                return AttachmentKind::DepthStencil;

            default:
                return AttachmentKind::Color;
        }
    }

    // The attachment point for a depth image, which throws for a color image.
    [[nodiscard]] GLenum depth_attachment(const AttachmentKind kind)
    {
        switch (kind)
        {
            case AttachmentKind::Depth:
                return GL_DEPTH_ATTACHMENT;

            case AttachmentKind::DepthStencil:
                return GL_DEPTH_STENCIL_ATTACHMENT;

            default:
                throw std::runtime_error("A color image can't be attached as depth");
        }
    }

    [[nodiscard]] std::string_view status_name(const GLenum status)
    {
        switch (status)
        {
            case GL_FRAMEBUFFER_UNDEFINED:                     return "undefined";
            case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:         return "an attachment is incomplete";
            case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT: return "nothing is attached";
            case GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:        return "a draw buffer has no attachment";
            case GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER:        return "the read buffer has no attachment";
            case GL_FRAMEBUFFER_UNSUPPORTED:                   return "this mix of formats isn't supported";
            case GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE:        return "the attachments have different numbers of samples";
            case GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS:      return "the attachments have different layers";
            default:                                           return "unknown";
        }
    }
}

Framebuffer::Framebuffer(const OpenGLFunctions& opengl)
    : OpenGLObject(opengl)
{
    if (id() == 0)
    {
        throw std::runtime_error("Failed to create framebuffer");
    }

    // A new framebuffer draws into and reads from color attachment 0. Until a color is attached, it has none,
    // as for a shadow map that only has depth.
    update_draw_buffers();
}

void Framebuffer::attach_color(const GLuint index, const Texture& texture)
{
    if (kind_of(texture.format()) != AttachmentKind::Color)
    {
        throw std::runtime_error("A depth texture can't be attached as color");
    }

    prepare_color(index, texture.width(), texture.height());
    opengl().named_framebuffer_texture(id(), GL_COLOR_ATTACHMENT0 + index, texture.id(), 0);
    update_draw_buffers();
}

void Framebuffer::attach_color(const GLuint index, const Renderbuffer& renderbuffer)
{
    if (kind_of(renderbuffer.format()) != AttachmentKind::Color)
    {
        throw std::runtime_error("A depth renderbuffer can't be attached as color");
    }

    prepare_color(index, renderbuffer.width(), renderbuffer.height());
    opengl().named_framebuffer_renderbuffer(id(), GL_COLOR_ATTACHMENT0 + index, GL_RENDERBUFFER, renderbuffer.id());
    update_draw_buffers();
}

void Framebuffer::attach_depth(const Texture& texture)
{
    const GLenum attachment = depth_attachment(kind_of(texture.format()));

    prepare_size(texture.width(), texture.height());
    opengl().named_framebuffer_texture(id(), attachment, texture.id(), 0);
}

void Framebuffer::attach_depth(const Renderbuffer& renderbuffer)
{
    const GLenum attachment = depth_attachment(kind_of(renderbuffer.format()));

    prepare_size(renderbuffer.width(), renderbuffer.height());
    opengl().named_framebuffer_renderbuffer(id(), attachment, GL_RENDERBUFFER, renderbuffer.id());
}

void Framebuffer::check_complete() const
{
    const GLenum status = opengl().check_named_framebuffer_status(id(), GL_FRAMEBUFFER);

    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        throw std::runtime_error(std::format("The framebuffer is incomplete: {} ({:#x})", status_name(status), status));
    }
}

void Framebuffer::bind() const
{
    opengl().bind_framebuffer(GL_FRAMEBUFFER, id());
    Commands::set_viewport(m_width, m_height);
}

void Framebuffer::bind_window(const OpenGLFunctions& opengl, const GLsizei width, const GLsizei height)
{
    // Framebuffer 0 is the window's own.
    opengl.bind_framebuffer(GL_FRAMEBUFFER, 0);
    Commands::set_viewport(width, height);
}

void Framebuffer::blit_to(const Framebuffer& target) const
{
    blit(target.id(), target.width(), target.height());
}

void Framebuffer::blit_to_window(const GLsizei width, const GLsizei height) const
{
    blit(0, width, height);
}

GLsizei Framebuffer::width() const
{
    return m_width;
}

GLsizei Framebuffer::height() const
{
    return m_height;
}

GLuint Framebuffer::create(const OpenGLFunctions& opengl)
{
    GLuint id = 0;
    opengl.create_framebuffers(1, &id);

    return id;
}

void Framebuffer::destroy(const OpenGLFunctions& opengl, const GLuint id)
{
    opengl.delete_framebuffers(1, &id);
}

void Framebuffer::prepare_color(const GLuint index, const GLsizei width, const GLsizei height)
{
    if (index >= MAX_COLOR_ATTACHMENTS)
    {
        throw std::runtime_error(std::format("Color attachment {} is out of range, the most is {}", index, MAX_COLOR_ATTACHMENTS - 1));
    }

    prepare_size(width, height);
    m_color_attached[index] = true;
}

void Framebuffer::prepare_size(const GLsizei width, const GLsizei height)
{
    // OpenGL would draw into the area all attachments share, which is rarely what was meant.
    if (m_width != 0 && (width != m_width || height != m_height))
    {
        throw std::runtime_error(std::format("A {} x {} image can't join a {} x {} framebuffer", width, height, m_width, m_height));
    }

    m_width  = width;
    m_height = height;
}

void Framebuffer::update_draw_buffers() const
{
    // Output n of the fragment shader goes to draw buffer n, so the list runs up to the highest attachment,
    // with GL_NONE for the gaps.
    std::array<GLenum, MAX_COLOR_ATTACHMENTS> draw_buffers { };
    GLsizei                                   count       { };
    GLenum                                    read_buffer { GL_NONE };

    for (GLuint index = 0; index < MAX_COLOR_ATTACHMENTS; ++index)
    {
        draw_buffers[index] = m_color_attached[index] ? GL_COLOR_ATTACHMENT0 + index : GL_NONE;

        if (m_color_attached[index])
        {
            count = static_cast<GLsizei>(index + 1);

            if (read_buffer == GL_NONE)
            {
                read_buffer = GL_COLOR_ATTACHMENT0 + index;
            }
        }
    }

    // Without color, the one draw buffer is GL_NONE.
    opengl().named_framebuffer_draw_buffers(id(), std::max(count, GLsizei { 1 }), draw_buffers.data());
    opengl().named_framebuffer_read_buffer(id(), read_buffer);
}

void Framebuffer::blit(const GLuint target, const GLsizei target_width, const GLsizei target_height) const
{
    const bool same_size = target_width == m_width && target_height == m_height;

    // OpenGL would only report these as GL_INVALID_OPERATION and copy nothing.
    if (is_multisampled(target))
    {
        throw std::runtime_error(target == 0
            ? "Can't blit into the window while it is multisampled. Create it with 1 sample and use a multisampled framebuffer instead"
            : "Can't blit into a multisampled framebuffer");
    }

    if (is_multisampled(id()) && !same_size)
    {
        throw std::runtime_error(std::format("A multisampled {} x {} framebuffer can only be blitted at the same size, not {} x {}", m_width, m_height, target_width, target_height));
    }

    // Stretching blends neighbouring pixels. At the same size, nearest copies each pixel exactly.
    const GLenum filter = same_size ? GL_NEAREST : GL_LINEAR;

    opengl().blit_named_framebuffer(id(), target, 0, 0, m_width, m_height, 0, 0, target_width, target_height, GL_COLOR_BUFFER_BIT, filter);
}

bool Framebuffer::is_multisampled(const GLuint framebuffer) const
{
    GLint sample_buffers = 0;
    opengl().get_named_framebuffer_parameter_iv(framebuffer, GL_SAMPLE_BUFFERS, &sample_buffers);

    return sample_buffers > 0;
}
