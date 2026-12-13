#include "buffer.hpp"

Buffer::Buffer(const OpenGLFunctions& opengl, const std::span<const std::byte> data, const BufferStorage storage)
    : OpenGLObject(opengl)
{
    opengl.named_buffer_storage(id(), static_cast<graphics::opengl::GLsizeiptr>(data.size()), data.data(), static_cast<graphics::opengl::GLbitfield>(storage));
}

void Buffer::update(const std::span<const std::byte> data, const graphics::opengl::GLintptr offset) const
{
    opengl().named_buffer_sub_data(id(), offset, static_cast<graphics::opengl::GLsizeiptr>(data.size()), data.data());
}

graphics::opengl::GLuint Buffer::create(const OpenGLFunctions& opengl)
{
    graphics::opengl::GLuint id = 0;
    opengl.create_buffers(1, &id);

    return id;
}

void Buffer::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_buffers(1, &id);
}
