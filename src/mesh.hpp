#pragma once

#include "buffer.hpp"
#include "geometry.hpp"
#include "opengl_functions.hpp"
#include "vertex_array.hpp"

// Geometry uploaded to the GPU: a vertex buffer, an index buffer and the vertex array that describes them.
class Mesh
{
public:
    Mesh(const OpenGLFunctions& opengl, const Geometry& geometry);

    Mesh(const Mesh&)            = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw() const;

private:
    Buffer      m_vertex_buffer;
    Buffer      m_index_buffer;
    VertexArray m_vertex_array;
    GLsizei     m_index_count = 0;
};
