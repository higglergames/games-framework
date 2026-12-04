#include "buffer.hpp"

Buffer::Buffer(const OpenGLFunctions& opengl, std::span<const std::byte> data)
    : m_opengl(opengl)
{
    m_opengl.create_buffers(1, &m_id);
    m_opengl.named_buffer_storage(m_id, static_cast<GLsizeiptr>(data.size()), data.data(), 0);
}

Buffer::~Buffer()
{
    m_opengl.delete_buffers(1, &m_id);
}

GLuint Buffer::id() const
{
    return m_id;
}
