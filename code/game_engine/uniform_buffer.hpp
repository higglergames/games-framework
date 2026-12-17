#pragma once

#include "shader_bindings.hpp"

#include "graphics/opengl/buffer.hpp"

// A buffer holding one Block for a shader's uniform block, attached to a binding point from ShaderBindings. Block
// must match the shader's std140 layout. It holds the binding point while it exists, so a second buffer on the
// same point throws rather than taking it over.
template <typename Block>
class UniformBuffer
{
    // Its bytes are copied to the buffer as they are.
    static_assert(std::is_trivially_copyable_v<Block>, "a uniform block must be trivially copyable");

public:
    explicit UniformBuffer(const graphics::opengl::GLuint binding)
        : m_claim(binding)
    {
        m_buffer.create();
        m_buffer.storage(as_bytes(Block { }), graphics::opengl::buffer_storage::dynamic);
        m_buffer.bind_base(graphics::opengl::buffer_target::uniform, binding);
    }

    ~UniformBuffer()
    {
        m_buffer.destroy();
    }

    // It owns its buffer, which can't be copied.
    UniformBuffer(const UniformBuffer&)            = delete;
    UniformBuffer& operator=(const UniformBuffer&) = delete;

    void set(const Block& block) const
    {
        m_buffer.update(as_bytes(block), 0);
    }

private:
    [[nodiscard]] static std::span<const std::byte> as_bytes(const Block& block)
    {
        return std::as_bytes(std::span { &block, 1 });
    }

    // Claimed before the buffer is made and freed after it is deleted.
    UniformBlockClaim        m_claim;
    graphics::opengl::Buffer m_buffer;
};
