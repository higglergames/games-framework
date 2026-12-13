#include "commands.hpp"

void Commands::set_viewport(graphics::opengl::GLsizei width, graphics::opengl::GLsizei height)
{
    glViewport(0, 0, width, height);
}

void Commands::clear(const ClearBuffer buffers)
{
    glClear(static_cast<graphics::opengl::GLbitfield>(buffers));
}

void Commands::draw(const Primitive primitive, const graphics::opengl::GLsizei vertex_count)
{
    glDrawArrays(static_cast<graphics::opengl::GLenum>(primitive), 0, vertex_count);
}

void Commands::draw_indexed(const Primitive primitive, const graphics::opengl::GLsizei index_count, const graphics::opengl::GLsizei first_index)
{
    // OpenGL takes where the indices start as a byte offset into the index buffer, passed as a pointer.
    const auto offset = static_cast<std::uintptr_t>(first_index) * sizeof(std::uint32_t);

    glDrawElements(static_cast<graphics::opengl::GLenum>(primitive), index_count, graphics::opengl::GL_UNSIGNED_INT, reinterpret_cast<const void*>(offset));
}
