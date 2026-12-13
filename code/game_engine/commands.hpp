#pragma once

#include "opengl_functions.hpp"
#include "core/rgb.hpp"

// The buffers Commands::clear can clear. Combine them with |.
enum class ClearBuffer : graphics::opengl::GLbitfield
{
    Color   = graphics::opengl::GL_COLOR_BUFFER_BIT,
    Depth   = graphics::opengl::GL_DEPTH_BUFFER_BIT,
    Stencil = graphics::opengl::GL_STENCIL_BUFFER_BIT
};

[[nodiscard]] constexpr ClearBuffer operator|(const ClearBuffer left, const ClearBuffer right)
{
    return static_cast<ClearBuffer>(static_cast<graphics::opengl::GLbitfield>(left) | static_cast<graphics::opengl::GLbitfield>(right));
}

// What the indices of a draw call join the vertices into.
enum class Primitive : graphics::opengl::GLenum
{
    // Two indices per line.
    Lines     = graphics::opengl::GL_LINES,

    // Three indices per triangle.
    Triangles = graphics::opengl::GL_TRIANGLES
};

// OpenGL commands that act on whatever is currently bound, such as draw calls. It holds only the functions, so
// making one is free.
class Commands
{
public:
    explicit Commands(const OpenGLFunctions& opengl);

    // Sets the area of the window that drawing maps to, from the bottom left corner.
    void set_viewport(graphics::opengl::GLsizei width, graphics::opengl::GLsizei height) const;

    // The color clear() fills the color buffer with.
    void set_clear_color(const core::rgb& color, float alpha) const;

    // Clears the given buffers.
    void clear(ClearBuffer buffers) const;

    // Draws primitives from the bound vertex array's index buffer, which must hold 32-bit indices, starting at
    // the index first_index.
    void draw_indexed(Primitive primitive, graphics::opengl::GLsizei index_count, graphics::opengl::GLsizei first_index = 0) const;

    // Draws primitives from vertex_count vertices in order, without an index buffer. With a vertex array that has
    // no attributes, the vertex shader makes the vertices itself from gl_VertexID.
    void draw(Primitive primitive, graphics::opengl::GLsizei vertex_count) const;

private:
    const OpenGLFunctions& m_opengl;
};
