#pragma once

#include "opengl_functions.hpp"

// OpenGL commands that act on whatever is currently bound, such as draw calls.
class Commands
{
public:
    Commands() = delete;

    // Sets the area of the window that drawing maps to, from the bottom left corner.
    static void set_viewport(GLsizei width, GLsizei height);

    // Clears the color and depth buffers. The color comes from glClearColor.
    static void clear();

    // Draws triangles from the bound vertex array's index buffer, which must hold 32-bit indices.
    static void draw_indexed_triangles(GLsizei index_count);
};
