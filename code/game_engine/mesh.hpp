#pragma once

#include "geometry.hpp"

#include "graphics/opengl/vertex_array.hpp"

// Geometry uploaded to the GPU: a vertex buffer, an index buffer and the vertex array that describes them.
// A Renderer draws it.
class Mesh
{
public:
    explicit Mesh(const Geometry& geometry);
    ~Mesh();

    // It owns its buffers and vertex array, which can't be copied.
    Mesh(const Mesh&)            = delete;
    Mesh& operator=(const Mesh&) = delete;

    [[nodiscard]] const graphics::opengl::VertexArray& vertex_array() const;
    [[nodiscard]] graphics::opengl::GLint               index_count() const;

private:
    graphics::opengl::Buffer      m_vertex_buffer;
    graphics::opengl::Buffer      m_index_buffer;
    graphics::opengl::VertexArray m_vertex_array;
    graphics::opengl::GLint       m_index_count { };
};
