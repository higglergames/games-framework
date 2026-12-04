#pragma once

#include "buffer.hpp"
#include "opengl_functions.hpp"

// Describes how vertex data is laid out in its buffers. Everything uses binding point 0 for now.
class VertexArray
{
public:
    explicit VertexArray(const OpenGLFunctions& opengl);
    ~VertexArray();

    VertexArray(const VertexArray&)            = delete;
    VertexArray& operator=(const VertexArray&) = delete;

    void set_vertex_buffer(const Buffer& buffer, GLsizei stride) const;
    void set_index_buffer(const Buffer& buffer) const;

    // A vertex attribute of float components, read at offset bytes into each vertex.
    void add_float_attribute(GLuint location, GLint components, GLuint offset) const;

    void bind() const;

private:
    const OpenGLFunctions& m_opengl;
    GLuint                 m_id = 0;
};
