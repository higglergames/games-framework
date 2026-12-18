#include "vertex_array.hpp"

#include "graphics/opengl/vertex_array_functions.hpp"

namespace
{
    constexpr graphics::opengl::GLuint BINDING = 0;
}

VertexArray::VertexArray(const OpenGLFunctions& opengl)
    : OpenGLObject(opengl)
{
}

void VertexArray::set_vertex_buffer(const graphics::opengl::Buffer& buffer, const graphics::opengl::GLsize stride) const
{
    graphics::opengl::glVertexArrayVertexBuffer(id(), BINDING, buffer.handle(), 0, stride);
}

void VertexArray::set_index_buffer(const graphics::opengl::Buffer& buffer) const
{
    graphics::opengl::glVertexArrayElementBuffer(id(), buffer.handle());
}

void VertexArray::add_float_attribute(const graphics::opengl::GLuint location, const graphics::opengl::GLint components, graphics::opengl::GLuint offset) const
{
    graphics::opengl::glVertexArrayAttribFormat(id(), location, components, graphics::opengl::GL_FLOAT, graphics::opengl::GL_FALSE, offset);
    graphics::opengl::glVertexArrayAttribBinding(id(), location, BINDING);

    graphics::opengl::glEnableVertexArrayAttrib(id(), location);
}

void VertexArray::bind() const
{
    graphics::opengl::glBindVertexArray(id());
}

graphics::opengl::GLuint VertexArray::create(const OpenGLFunctions&)
{
    graphics::opengl::GLuint id = 0;
    graphics::opengl::glCreateVertexArrays(1, &id);

    return id;
}

void VertexArray::destroy(const OpenGLFunctions&, const graphics::opengl::GLuint id)
{
    graphics::opengl::glDeleteVertexArrays(1, &id);
}
