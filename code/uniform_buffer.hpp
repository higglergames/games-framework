#pragma once

#include "buffer.hpp"
#include "opengl_functions.hpp"

// A buffer holding one Block for a shader's uniform block, attached to a binding point. Block must match
// the shader's std140 layout.
template <typename Block>
class UniformBuffer
{
public:
    UniformBuffer(const OpenGLFunctions& opengl, const GLuint binding)
        : m_buffer(opengl, as_bytes(Block { }), BufferStorage::Dynamic)
    {
        opengl.bind_buffer_base(GL_UNIFORM_BUFFER, binding, m_buffer.id());
    }

    void set(const Block& block) const
    {
        m_buffer.update(as_bytes(block));
    }

private:
    [[nodiscard]] static std::span<const std::byte> as_bytes(const Block& block)
    {
        return std::as_bytes(std::span { &block, 1 });
    }

    Buffer m_buffer;
};
