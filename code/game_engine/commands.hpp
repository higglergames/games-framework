#pragma once

#include "opengl_functions.hpp"

// The buffers Commands::clear can clear. Combine them with |.
enum class ClearBuffer : GLbitfield
{
    Color   = GL_COLOR_BUFFER_BIT,
    Depth   = GL_DEPTH_BUFFER_BIT,
    Stencil = GL_STENCIL_BUFFER_BIT
};

[[nodiscard]] constexpr ClearBuffer operator|(const ClearBuffer left, const ClearBuffer right)
{
    return static_cast<ClearBuffer>(static_cast<GLbitfield>(left) | static_cast<GLbitfield>(right));
}

// What the indices of a draw call join the vertices into.
enum class Primitive : GLenum
{
    // Two indices per line.
    Lines     = GL_LINES,

    // Three indices per triangle.
    Triangles = GL_TRIANGLES
};

// OpenGL commands that act on whatever is currently bound, such as draw calls.
class Commands
{
public:
    // Only static functions: there is nothing to create.
    Commands() = delete;

    // Sets the area of the window that drawing maps to, from the bottom left corner.
    static void set_viewport(GLsizei width, GLsizei height);

    // Clears the given buffers. The color comes from glClearColor.
    static void clear(ClearBuffer buffers);

    // Draws primitives from the bound vertex array's index buffer, which must hold 32-bit indices, starting at
    // the index first_index.
    static void draw_indexed(Primitive primitive, GLsizei index_count, GLsizei first_index = 0);

    // Draws primitives from vertex_count vertices in order, without an index buffer. With a vertex array that has
    // no attributes, the vertex shader makes the vertices itself from gl_VertexID.
    static void draw(Primitive primitive, GLsizei vertex_count);
};
