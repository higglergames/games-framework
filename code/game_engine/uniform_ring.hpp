#pragma once

#include "opengl_functions.hpp"
#include "shader_bindings.hpp"

#include "graphics/opengl/buffer.hpp"

// Two uniform blocks that change with every draw, such as an object's placement and its material. Each draw's pair
// goes to a slot of its own in one buffer, which is then attached to the two binding points with
// glBindBufferRange. A draw then never writes over blocks an earlier draw that the GPU hasn't finished yet still
// reads, which would make the driver wait for it or copy the buffer. The buffer holds FRAMES frames of slots, and
// each frame writes to its own part, so the GPU is long done with a part by the time it is written again. A frame
// that draws more than there are slots for starts its part over, which is still right but slower, and the next
// frame has room for as many as it drew. Both blocks must match the shaders' std140 layouts.
template <typename First, typename Second>
class UniformRing
{
    // Their bytes are copied to the buffer as they are.
    static_assert(std::is_trivially_copyable_v<First> && std::is_trivially_copyable_v<Second>, "uniform blocks must be trivially copyable");

public:
    UniformRing(const OpenGLFunctions& opengl, const graphics::opengl::GLuint first_binding, const graphics::opengl::GLuint second_binding)
        : m_opengl(opengl)
        , m_first_claim(first_binding)
        , m_second_claim(second_binding)
    {
        // INFO each range's offset has to be a multiple of this, which the driver chooses: often 256, or 16.
        graphics::opengl::GLint alignment = 0;
        m_opengl.get_integer_v(UNIFORM_BUFFER_OFFSET_ALIGNMENT, &alignment);

        const auto step = static_cast<std::size_t>(std::max(alignment, 1));

        m_second_offset = round_up(sizeof(First), step);
        m_stride        = round_up(m_second_offset + sizeof(Second), step);
        m_staging.assign(m_stride, std::byte { });

        make_buffer();
    }

    ~UniformRing()
    {
        m_buffer.destroy();
    }

    // It owns its buffer, which can't be copied.
    UniformRing(const UniformRing&)            = delete;
    UniformRing& operator=(const UniformRing&) = delete;

    // Moves on to the next frame's part of the buffer, made larger first if the last frame ran out of slots.
    void begin_frame()
    {
        if (m_used > m_slots_per_frame)
        {
            m_slots_per_frame = std::bit_ceil(m_used);

            m_buffer.destroy();
            make_buffer();

            std::println("The per-draw uniform buffer grew to {} draws a frame", m_slots_per_frame);
        }

        m_frame = (m_frame + 1) % FRAMES;
        m_used  = 0;
    }

    // Writes the two blocks to the next slot and attaches them, for the next draw.
    void set(const First& first, const Second& second)
    {
        const std::size_t slot   = m_used % m_slots_per_frame;
        const std::size_t offset = (m_frame * m_slots_per_frame + slot) * m_stride;

        std::memcpy(m_staging.data(), &first, sizeof(First));
        std::memcpy(m_staging.data() + m_second_offset, &second, sizeof(Second));

        m_buffer.update(m_staging, static_cast<graphics::opengl::GLintptr>(offset));

        bind(m_first_claim.binding(), offset, sizeof(First));
        bind(m_second_claim.binding(), offset + m_second_offset, sizeof(Second));

        ++m_used;
    }

private:
    // How many frames of slots the buffer holds: the GPU can be this many frames behind before a part is written
    // while it may still read it. Drivers queue up to about 3.
    static constexpr std::size_t FRAMES = 3;

    // Slots each frame has at first, which grows when a frame draws more.
    static constexpr std::size_t FIRST_SLOTS_PER_FRAME = 1024;

    static constexpr graphics::opengl::GLenum UNIFORM_BUFFER_OFFSET_ALIGNMENT = 0x8A34;

    [[nodiscard]] static std::size_t round_up(const std::size_t value, const std::size_t step)
    {
        return (value + step - 1) / step * step;
    }

    void make_buffer()
    {
        const std::vector<std::byte> zeros(FRAMES * m_slots_per_frame * m_stride);

        m_buffer.create();
        m_buffer.storage(zeros, graphics::opengl::buffer_storage::dynamic);
    }

    void bind(const graphics::opengl::GLuint binding, const std::size_t offset, const std::size_t size) const
    {
        m_opengl.bind_buffer_range(std::to_underlying(graphics::opengl::buffer_target::uniform), binding, m_buffer.handle(), static_cast<graphics::opengl::GLintptr>(offset), static_cast<graphics::opengl::GLsizeptr>(size));
    }

    const OpenGLFunctions& m_opengl;

    // Claimed before the buffer is made and freed after it is deleted.
    UniformBlockClaim m_first_claim;
    UniformBlockClaim m_second_claim;

    // Where the second block starts in a slot, and how far apart slots are, both multiples of the alignment.
    std::size_t m_second_offset { };
    std::size_t m_stride        { };

    // One slot's bytes, put together before they are copied to the buffer in one call.
    std::vector<std::byte> m_staging;

    // How many slots each frame's part has, which part is this frame's, and how many draws it has had.
    std::size_t m_slots_per_frame { FIRST_SLOTS_PER_FRAME };
    std::size_t m_frame           { };
    std::size_t m_used            { };

    graphics::opengl::Buffer m_buffer;
};
