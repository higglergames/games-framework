#include "framebuffer.hpp"

#include "graphics/opengl/commands.hpp"
#include "graphics/opengl/pipeline.hpp"

namespace
{
    // Where an image of a given format is attached.
    enum class AttachmentKind
    {
        Color,
        Depth,
        DepthStencil
    };

    [[nodiscard]] AttachmentKind kind_of(const graphics::opengl::texture_format format)
    {
        switch (format)
        {
            case graphics::opengl::texture_format::depth24:
            case graphics::opengl::texture_format::depth32f:
                return AttachmentKind::Depth;

            case graphics::opengl::texture_format::depth24_stencil8:
                return AttachmentKind::DepthStencil;

            default:
                return AttachmentKind::Color;
        }
    }

    // The attachment point for a depth image, which throws for a color image.
    [[nodiscard]] graphics::opengl::GLenum depth_attachment(const AttachmentKind kind)
    {
        switch (kind)
        {
            case AttachmentKind::Depth:
                return graphics::opengl::GL_DEPTH_ATTACHMENT;

            case AttachmentKind::DepthStencil:
                return graphics::opengl::GL_DEPTH_STENCIL_ATTACHMENT;

            default:
                throw std::runtime_error("A color image can't be attached as depth");
        }
    }

    [[nodiscard]] std::string_view status_name(const graphics::opengl::GLenum status)
    {
        switch (status)
        {
            case graphics::opengl::GL_FRAMEBUFFER_UNDEFINED:                     return "undefined";
            case graphics::opengl::GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:         return "an attachment is incomplete";
            case graphics::opengl::GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT: return "nothing is attached";
            case graphics::opengl::GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:        return "a draw buffer has no attachment";
            case graphics::opengl::GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER:        return "the read buffer has no attachment";
            case graphics::opengl::GL_FRAMEBUFFER_UNSUPPORTED:                   return "this mix of formats isn't supported";
            case graphics::opengl::GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE:        return "the attachments have different numbers of samples";
            case graphics::opengl::GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS:      return "the attachments have different layers";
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

void Framebuffer::attach_color(const graphics::opengl::GLuint index, const Texture& texture)
{
    assert(!texture.has_mipmaps() && "only the largest level is drawn into, so shaders would read undefined smaller ones");

    if (kind_of(texture.format()) != AttachmentKind::Color)
    {
        throw std::runtime_error("A depth texture can't be attached as color");
    }

    prepare_color(index, texture.width(), texture.height());
    opengl().named_framebuffer_texture(id(), graphics::opengl::GL_COLOR_ATTACHMENT0 + index, texture.handle(), 0);
    update_draw_buffers();
}

void Framebuffer::attach_color(const graphics::opengl::GLuint index, const Renderbuffer& renderbuffer)
{
    if (kind_of(renderbuffer.format()) != AttachmentKind::Color)
    {
        throw std::runtime_error("A depth renderbuffer can't be attached as color");
    }

    prepare_color(index, renderbuffer.width(), renderbuffer.height());
    opengl().named_framebuffer_renderbuffer(id(), graphics::opengl::GL_COLOR_ATTACHMENT0 + index, graphics::opengl::GL_RENDERBUFFER, renderbuffer.id());
    update_draw_buffers();
}

void Framebuffer::attach_depth(const Texture& texture)
{
    assert(!texture.has_mipmaps() && "only the largest level is drawn into, so shaders would read undefined smaller ones");

    const graphics::opengl::GLenum attachment = depth_attachment(kind_of(texture.format()));

    prepare_size(texture.width(), texture.height());
    opengl().named_framebuffer_texture(id(), attachment, texture.handle(), 0);
}

void Framebuffer::attach_depth(const Renderbuffer& renderbuffer)
{
    const graphics::opengl::GLenum attachment = depth_attachment(kind_of(renderbuffer.format()));

    prepare_size(renderbuffer.width(), renderbuffer.height());
    opengl().named_framebuffer_renderbuffer(id(), attachment, graphics::opengl::GL_RENDERBUFFER, renderbuffer.id());
}

void Framebuffer::check_complete() const
{
    const graphics::opengl::GLenum status = opengl().check_named_framebuffer_status(id(), graphics::opengl::GL_FRAMEBUFFER);

    if (status != graphics::opengl::GL_FRAMEBUFFER_COMPLETE)
    {
        throw std::runtime_error(std::format("The framebuffer is incomplete: {} ({:#x})", status_name(status), status));
    }
}

void Framebuffer::bind() const
{
    opengl().bind_framebuffer(graphics::opengl::GL_FRAMEBUFFER, id());

    graphics::opengl::Commands::viewport(0, 0, m_width, m_height);
}

void Framebuffer::bind_window(const OpenGLFunctions& opengl, const graphics::opengl::GLint width, const graphics::opengl::GLint height)
{
    opengl.bind_framebuffer(graphics::opengl::GL_FRAMEBUFFER, 0);

    graphics::opengl::Commands::viewport(0, 0, width, height);
}

Image Framebuffer::read_window(const OpenGLFunctions& opengl, const graphics::opengl::GLint width, const graphics::opengl::GLint height)
{
    bind_window(opengl, width, height);

    const std::size_t row_size = static_cast<std::size_t>(width) * Image::BYTES_PER_PIXEL;

    std::vector<std::byte> read(row_size * static_cast<std::size_t>(height));

    opengl.read_pixels(0, 0, width, height, graphics::opengl::GL_RGBA, graphics::opengl::GL_UNSIGNED_BYTE, read.data());

    // OpenGL's rows go from the bottom up, and an image's from the top down.
    std::vector<std::byte> pixels;
    pixels.reserve(read.size());

    for (const auto row : read | std::views::chunk(row_size) | std::views::reverse)
    {
        pixels.append_range(row);
    }

    // The window's alpha is whatever was drawn last, and doesn't show.
    for (std::size_t alpha = Image::BYTES_PER_PIXEL - 1; alpha < pixels.size(); alpha += Image::BYTES_PER_PIXEL)
    {
        pixels[alpha] = std::byte { 255 };
    }

    return Image { width, height, std::move(pixels) };
}

void Framebuffer::blit_to(const Framebuffer& target) const
{
    blit(target.id(), target.width(), target.height());
}

void Framebuffer::blit_to_window(const graphics::opengl::GLint width, const graphics::opengl::GLint height) const
{
    blit(0, width, height);
}

graphics::opengl::GLint Framebuffer::width() const
{
    return m_width;
}

graphics::opengl::GLint Framebuffer::height() const
{
    return m_height;
}

graphics::opengl::GLuint Framebuffer::create(const OpenGLFunctions& opengl)
{
    graphics::opengl::GLuint id = 0;
    opengl.create_framebuffers(1, &id);

    return id;
}

void Framebuffer::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_framebuffers(1, &id);
}

void Framebuffer::prepare_color(const graphics::opengl::GLuint index, const graphics::opengl::GLint width, const graphics::opengl::GLint height)
{
    if (index >= MAX_COLOR_ATTACHMENTS)
    {
        throw std::runtime_error(std::format("Color attachment {} is out of range, the most is {}", index, MAX_COLOR_ATTACHMENTS - 1));
    }

    prepare_size(width, height);
    m_color_attached[index] = true;
}

void Framebuffer::prepare_size(const graphics::opengl::GLint width, const graphics::opengl::GLint height)
{
    // OpenGL would draw into the area all attachments share, which is rarely what was meant.
    if (m_width != 0 && (width != m_width || height != m_height))
    {
        throw std::runtime_error(std::format("A {} x {} image can't join a {} x {} framebuffer", width, height, m_width, m_height));
    }

    m_width  = width;
    m_height = height;
}

void Framebuffer::update_draw_buffers()
{
    // Output n of the fragment shader goes to draw buffer n, so the list runs up to the highest attachment,
    // with GL_NONE for the gaps.
    std::array<graphics::opengl::GLenum, MAX_COLOR_ATTACHMENTS> draw_buffers { };
    graphics::opengl::GLint                                     count       { };
    auto read_buffer { graphics::opengl::GL_NONE };

    for (graphics::opengl::GLuint index = 0; index < MAX_COLOR_ATTACHMENTS; ++index)
    {
        draw_buffers[index] = m_color_attached[index] ? graphics::opengl::GL_COLOR_ATTACHMENT0 + index : graphics::opengl::GL_NONE;

        if (m_color_attached[index])
        {
            count = static_cast<graphics::opengl::GLint>(index + 1);

            if (read_buffer == graphics::opengl::GL_NONE)
            {
                read_buffer = graphics::opengl::GL_COLOR_ATTACHMENT0 + index;
            }
        }
    }

    // Without color, the one draw buffer is GL_NONE.
    opengl().named_framebuffer_draw_buffers(id(), std::max(count, graphics::opengl::GLint { 1 }), draw_buffers.data());
    opengl().named_framebuffer_read_buffer(id(), read_buffer);
}

void Framebuffer::blit(const graphics::opengl::GLuint target, const graphics::opengl::GLint target_width, const graphics::opengl::GLint target_height) const
{
    const bool same_size = target_width == m_width && target_height == m_height;

    const graphics::opengl::GLint samples        = samples_of(id());
    const graphics::opengl::GLint target_samples = samples_of(target);

    // OpenGL would only report these as GL_INVALID_OPERATION and copy nothing.
    if (samples > 0 && target_samples > 0 && samples != target_samples)
    {
        throw std::runtime_error(std::format("A framebuffer with {} samples per pixel can't be blitted into one with {}", samples, target_samples));
    }

    if ((samples > 0 || target_samples > 0) && !same_size)
    {
        throw std::runtime_error(std::format("A multisampled blit can't stretch {} x {} to {} x {}", m_width, m_height, target_width, target_height));
    }

    // Stretching blends neighbouring pixels. At the same size, nearest copies each pixel exactly.
    const graphics::opengl::GLenum filter = same_size ? graphics::opengl::GL_NEAREST : graphics::opengl::GL_LINEAR;

    // Without this, a blit copies the values as they are, so a linear image would come out dark in an sRGB target.
    // It only changes how sRGB images are read and written.
    graphics::opengl::Pipeline::enable(graphics::opengl::pipeline_option::framebuffer_srgb);

    opengl().blit_named_framebuffer(id(), target, 0, 0, m_width, m_height, 0, 0, target_width, target_height, graphics::opengl::GL_COLOR_BUFFER_BIT, filter);
}

graphics::opengl::GLint Framebuffer::samples_of(const graphics::opengl::GLuint framebuffer) const
{
    graphics::opengl::GLint samples = 0;
    opengl().get_named_framebuffer_parameter_iv(framebuffer, graphics::opengl::GL_SAMPLES, &samples);

    return samples;
}
