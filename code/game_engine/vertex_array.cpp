#include "vertex_array.hpp"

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
    opengl().vertex_array_vertex_buffer(id(), BINDING, buffer.handle(), 0, stride);
}

void VertexArray::set_index_buffer(const graphics::opengl::Buffer& buffer) const
{
    opengl().vertex_array_element_buffer(id(), buffer.handle());
}

void VertexArray::add_float_attribute(const graphics::opengl::GLuint location, const graphics::opengl::GLint components, graphics::opengl::GLuint offset) const
{
    opengl().enable_vertex_array_attrib(id(), location);
    opengl().vertex_array_attrib_format(id(), location, components, graphics::opengl::GL_FLOAT, graphics::opengl::GL_FALSE, offset);
    opengl().vertex_array_attrib_binding(id(), location, BINDING);
}

void VertexArray::bind() const
{
    opengl().bind_vertex_array(id());
}

graphics::opengl::GLuint VertexArray::create(const OpenGLFunctions& opengl)
{
    graphics::opengl::GLuint id = 0;
    opengl.create_vertex_arrays(1, &id);

    return id;
}

void VertexArray::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_vertex_arrays(1, &id);
}
