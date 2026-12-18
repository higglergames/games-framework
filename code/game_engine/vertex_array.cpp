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

void VertexArray::add_attribute(const graphics::opengl::vertex_array_attribute& attribute) const
{
    graphics::opengl::glVertexArrayAttribFormat(id(), attribute.location, attribute.components, std::to_underlying(attribute.type), graphics::opengl::GL_FALSE, attribute.offset);
    graphics::opengl::glVertexArrayAttribBinding(id(), attribute.location, BINDING);

    graphics::opengl::glEnableVertexArrayAttrib(id(), attribute.location);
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
