#include "renderbuffer.hpp"

Renderbuffer::Renderbuffer(const OpenGLFunctions& opengl, const settings& settings)
    : OpenGLObject(opengl)
    , m_settings(settings)
{
    if (id() == 0)
    {
        throw std::runtime_error("Failed to create renderbuffer");
    }

    if (m_settings.width <= 0 || m_settings.height <= 0 || m_settings.samples <= 0)
    {
        throw std::runtime_error(std::format("A renderbuffer can't be {} x {} with {} samples", m_settings.width, m_settings.height, m_settings.samples));
    }

    // OpenGL counts a renderbuffer without multisampling as 0 samples.
    const graphics::opengl::GLsizei samples = m_settings.samples > 1 ? m_settings.samples : 0;

    opengl.named_renderbuffer_storage_multisample(id(), samples, static_cast<graphics::opengl::GLenum>(m_settings.format), m_settings.width, m_settings.height);
}

graphics::opengl::GLsizei Renderbuffer::width() const
{
    return m_settings.width;
}

graphics::opengl::GLsizei Renderbuffer::height() const
{
    return m_settings.height;
}

RenderbufferFormat Renderbuffer::format() const
{
    return m_settings.format;
}

graphics::opengl::GLuint Renderbuffer::create(const OpenGLFunctions& opengl)
{
    graphics::opengl::GLuint id = 0;
    opengl.create_renderbuffers(1, &id);

    return id;
}

void Renderbuffer::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_renderbuffers(1, &id);
}
