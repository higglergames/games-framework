#include "commands.hpp"

void Commands::set_viewport(GLsizei width, GLsizei height)
{
    glViewport(0, 0, width, height);
}

void Commands::clear(const ClearBuffer buffers)
{
    glClear(static_cast<GLbitfield>(buffers));
}

void Commands::draw(const Primitive primitive, const GLsizei vertex_count)
{
    glDrawArrays(static_cast<GLenum>(primitive), 0, vertex_count);
}

void Commands::draw_indexed(const Primitive primitive, const GLsizei index_count, const GLsizei first_index)
{
    // OpenGL takes where the indices start as a byte offset into the index buffer, passed as a pointer.
    const auto offset = static_cast<std::uintptr_t>(first_index) * sizeof(std::uint32_t);

    glDrawElements(static_cast<GLenum>(primitive), index_count, GL_UNSIGNED_INT, reinterpret_cast<const void*>(offset));
}
