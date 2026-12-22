#include "renderbuffer.hpp"

#include "graphics/opengl/context.hpp"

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

    graphics::opengl::GLint maximum_size    = 0;
    graphics::opengl::GLint maximum_samples = 0;
    graphics::opengl::Context::get_integer(graphics::opengl::context_state::max_renderbuffer_size, &maximum_size);
    graphics::opengl::Context::get_integer(graphics::opengl::context_state::max_samples, &maximum_samples);

    // OpenGL would only report this as an error and leave the renderbuffer without storage.
    if (m_settings.width > maximum_size || m_settings.height > maximum_size || m_settings.samples > maximum_samples)
    {
        throw std::runtime_error(std::format("A renderbuffer can't be {} x {} with {} samples: the graphics driver allows up to {} on a side and {} samples", m_settings.width, m_settings.height, m_settings.samples, maximum_size, maximum_samples));
    }

    // OpenGL counts a renderbuffer without multisampling as 0 samples.
    const graphics::opengl::GLsize samples = m_settings.samples > 1 ? m_settings.samples : 0;

    opengl.named_renderbuffer_storage_multisample(id(), samples, std::to_underlying(m_settings.format), m_settings.width, m_settings.height);
}

graphics::opengl::GLsize Renderbuffer::width() const
{
    return m_settings.width;
}

graphics::opengl::GLsize Renderbuffer::height() const
{
    return m_settings.height;
}

graphics::opengl::texture_format Renderbuffer::format() const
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
