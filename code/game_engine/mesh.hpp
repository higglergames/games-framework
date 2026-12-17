#pragma once

#include "graphics/opengl/buffer.hpp"
#include "geometry.hpp"
#include "opengl_functions.hpp"
#include "vertex_array.hpp"

// Geometry uploaded to the GPU: a vertex buffer, an index buffer and the vertex array that describes them.
// A Renderer draws it.
class Mesh
{
public:
    Mesh(const OpenGLFunctions& opengl, const Geometry& geometry);
    ~Mesh();

    // It owns its buffers and vertex array, which can't be copied.
    Mesh(const Mesh&)            = delete;
    Mesh& operator=(const Mesh&) = delete;

    [[nodiscard]] const VertexArray& vertex_array() const;
    [[nodiscard]] graphics::opengl::GLsize            index_count() const;

private:
    graphics::opengl::Buffer m_vertex_buffer;
    graphics::opengl::Buffer m_index_buffer;
    VertexArray              m_vertex_array;
    graphics::opengl::GLsize m_index_count { };
};
