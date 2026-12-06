#include "commands.hpp"

void Commands::set_viewport(GLsizei width, GLsizei height)
{
    glViewport(0, 0, width, height);
}

void Commands::clear(const ClearBuffer buffers)
{
    glClear(static_cast<GLbitfield>(buffers));
}

void Commands::draw_indexed(const Primitive primitive, const GLsizei index_count)
{
    glDrawElements(static_cast<GLenum>(primitive), index_count, GL_UNSIGNED_INT, nullptr);
}
