#include "vertex_array.hpp"

namespace
{
    constexpr GLuint BINDING = 0;
}

VertexArray::VertexArray(const OpenGLFunctions& opengl)
    : m_opengl(opengl)
{
    m_opengl.create_vertex_arrays(1, &m_id);
}

VertexArray::~VertexArray()
{
    m_opengl.delete_vertex_arrays(1, &m_id);
}

void VertexArray::set_vertex_buffer(const Buffer& buffer, GLsizei stride) const
{
    m_opengl.vertex_array_vertex_buffer(m_id, BINDING, buffer.id(), 0, stride);
}

void VertexArray::set_index_buffer(const Buffer& buffer) const
{
    m_opengl.vertex_array_element_buffer(m_id, buffer.id());
}

void VertexArray::add_float_attribute(GLuint location, GLint components, GLuint offset) const
{
    m_opengl.enable_vertex_array_attrib(m_id, location);
    m_opengl.vertex_array_attrib_format(m_id, location, components, GL_FLOAT, GL_FALSE, offset);
    m_opengl.vertex_array_attrib_binding(m_id, location, BINDING);
}

void VertexArray::bind() const
{
    m_opengl.bind_vertex_array(m_id);
}
