#include "commands.hpp"

Commands::Commands(const OpenGLFunctions& opengl)
    : m_opengl(opengl)
{
}

void Commands::set_viewport(const graphics::opengl::GLsizei width, const graphics::opengl::GLsizei height) const
{
    m_opengl.viewport(0, 0, width, height);
}

void Commands::set_clear_color(const core::rgb& color, const float alpha) const
{
    m_opengl.clear_color(color.r, color.g, color.b, alpha);
}

void Commands::clear(const ClearBuffer buffers) const
{
    m_opengl.clear(static_cast<graphics::opengl::GLbitfield>(buffers));
}

void Commands::draw(const Primitive primitive, const graphics::opengl::GLsizei vertex_count) const
{
    m_opengl.draw_arrays(static_cast<graphics::opengl::GLenum>(primitive), 0, vertex_count);
}

void Commands::draw_indexed(const Primitive primitive, const graphics::opengl::GLsizei index_count, const graphics::opengl::GLsizei first_index) const
{
    // OpenGL takes where the indices start as a byte offset into the index buffer, passed as a pointer.
    const auto offset = static_cast<std::uintptr_t>(first_index) * sizeof(std::uint32_t);

    m_opengl.draw_elements(static_cast<graphics::opengl::GLenum>(primitive), index_count, graphics::opengl::GL_UNSIGNED_INT, reinterpret_cast<const void*>(offset));
}
