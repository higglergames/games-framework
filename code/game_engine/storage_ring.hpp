#pragma once

#include "opengl_functions.hpp"

#include "graphics/opengl/buffer.hpp"

// A shader storage buffer of Elements written anew each frame, such as the placements of everything drawn
// instanced, attached to a binding point from ShaderBindings. It holds FRAMES frames of elements, and each frame
// writes its own part, so the GPU is long done with a part by the time it is written again. When a frame writes
// more than its part holds, the buffer is made again larger at once; draws already made keep the old one until
// the GPU is done with it. Element must match the shader's std430 layout.
template <typename Element>
class StorageRing
{
    // Its bytes are copied to the buffer as they are.
    static_assert(std::is_trivially_copyable_v<Element>, "a storage buffer's elements must be trivially copyable");

public:
    StorageRing(const OpenGLFunctions& opengl, const graphics::opengl::GLuint binding)
        : m_opengl(opengl)
        , m_binding(binding)
    {
        make_buffer();
    }

    ~StorageRing()
    {
        m_buffer.destroy();
    }

    // It owns its buffer, which can't be copied.
    StorageRing(const StorageRing&)            = delete;
    StorageRing& operator=(const StorageRing&) = delete;

    // Moves on to the next frame's part of the buffer.
    void begin_frame()
    {
        m_frame = (m_frame + 1) % FRAMES;
        m_used  = 0;
    }

    // Writes the elements after the ones written this frame, and attaches the buffer. Returns the index of the
    // first of them in the whole buffer, for the shader to start reading at.
    [[nodiscard]] std::size_t write(const std::span<const Element> elements)
    {
        if (m_used + elements.size() > m_per_frame)
        {
            m_per_frame = std::bit_ceil(m_used + elements.size());

            m_buffer.destroy();
            make_buffer();

            std::println("The instance buffer grew to {} instances a frame", m_per_frame);
        }

        const std::size_t first = m_frame * m_per_frame + m_used;

        m_buffer.update(std::as_bytes(elements), static_cast<graphics::opengl::GLintptr>(first * sizeof(Element)));
        m_opengl.bind_buffer_range(SHADER_STORAGE_BUFFER, m_binding, m_buffer.handle(), 0, static_cast<graphics::opengl::GLsizeptr>(FRAMES * m_per_frame * sizeof(Element)));

        m_used += elements.size();

        return first;
    }

private:
    // How many frames of elements the buffer holds: the GPU can be this many frames behind before a part is
    // written while it may still read it. Drivers queue up to about 3.
    static constexpr std::size_t FRAMES = 3;

    // Elements each frame has at first, which grows when a frame writes more.
    static constexpr std::size_t FIRST_PER_FRAME = 1024;

    static constexpr graphics::opengl::GLenum SHADER_STORAGE_BUFFER = 0x90D2;

    void make_buffer()
    {
        const std::vector<std::byte> zeros(FRAMES * m_per_frame * sizeof(Element));

        m_buffer.create();
        m_buffer.storage(zeros, graphics::opengl::buffer_storage::dynamic);
    }

    const OpenGLFunctions&   m_opengl;
    graphics::opengl::GLuint m_binding;

    // How many elements each frame's part holds, which part is this frame's, and how many it has written.
    std::size_t m_per_frame { FIRST_PER_FRAME };
    std::size_t m_frame     { };
    std::size_t m_used      { };

    graphics::opengl::Buffer m_buffer;
};
