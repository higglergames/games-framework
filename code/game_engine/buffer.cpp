#include "buffer.hpp"

#include "graphics/opengl/buffer_functions.hpp"

void Buffer::storage(const std::span<const std::byte> data, const graphics::opengl::buffer_storage storage) const
{
    graphics::opengl::glNamedBufferStorage(_handle, static_cast<graphics::opengl::GLsizeptr>(data.size()), data.data(), std::to_underlying(storage));
}

void Buffer::update(const std::span<const std::byte> data, const graphics::opengl::GLintptr offset) const
{
    graphics::opengl::glNamedBufferSubData(_handle, offset, static_cast<graphics::opengl::GLsizeptr>(data.size()), data.data());
}

void Buffer::create()
{
    graphics::opengl::glCreateBuffers(1, &_handle);
}

void Buffer::destroy()
{
    graphics::opengl::glDeleteBuffers(1, &_handle);

    _handle = 0;
}
