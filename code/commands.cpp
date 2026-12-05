#include "commands.hpp"

void Commands::set_viewport(GLsizei width, GLsizei height)
{
    glViewport(0, 0, width, height);
}

void Commands::clear(const ClearBuffer buffers)
{
    glClear(static_cast<GLbitfield>(buffers));
}

void Commands::draw_indexed_triangles(GLsizei index_count)
{
    glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
}
