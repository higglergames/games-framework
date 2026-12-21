#include "mesh.hpp"

constexpr graphics::opengl::GLuint POSITION_LOCATION = 0;
constexpr graphics::opengl::GLuint   NORMAL_LOCATION = 1;

Mesh::Mesh(const Geometry& geometry)
    : m_index_count(static_cast<graphics::opengl::GLsize>(geometry.indices().size()))
{
    m_vertex_array.create();

    // The buffers have no storage flags, so their data is set once and never changed.
    m_vertex_buffer.create();
    m_vertex_buffer.allocate(std::as_bytes(std::span { geometry.vertices() }), graphics::opengl::buffer_flags::none);

    m_index_buffer.create();
    m_index_buffer.allocate(std::as_bytes(std::span { geometry.indices() }), graphics::opengl::buffer_flags::none);

    m_vertex_array.attach_vertices_buffer(m_vertex_buffer, sizeof(vertex));
    m_vertex_array.attach_elements_buffer(m_index_buffer);

    m_vertex_array.set_attribute({ .location = POSITION_LOCATION, .components = 3, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(vertex, position) });
    m_vertex_array.set_attribute({ .location = NORMAL_LOCATION, .components = 3, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(vertex, normal) });
}

Mesh::~Mesh()
{
    m_vertex_array.destroy();
    m_vertex_buffer.destroy();
    m_index_buffer.destroy();
}

const graphics::opengl::VertexArray& Mesh::vertex_array() const
{
    return m_vertex_array;
}

graphics::opengl::GLsize Mesh::index_count() const
{
    return m_index_count;
}
