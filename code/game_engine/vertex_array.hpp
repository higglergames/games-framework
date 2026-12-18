#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"

#include "graphics/opengl/buffer.hpp"

// Describes how vertex data is laid out in its buffers. Everything uses binding point 0 for now.
class VertexArray : public OpenGLObject<VertexArray>
{
public:
    explicit VertexArray(const OpenGLFunctions& opengl);

    void set_vertex_buffer(const graphics::opengl::Buffer& buffer, graphics::opengl::GLsize stride) const;
    void set_index_buffer(const graphics::opengl::Buffer& buffer) const;

    // A vertex attribute of float components, read at offset bytes into each vertex.
    void add_float_attribute(graphics::opengl::GLuint location, graphics::opengl::GLint components, graphics::opengl::GLuint offset) const;

    void bind() const;

private:
    friend class OpenGLObject<VertexArray>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);
};
