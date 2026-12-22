#pragma once

#include "screen_quads.hpp"
#include "graphics/opengl/commands.hpp"
#include "graphics/opengl/vertex_array.hpp"

// When QuadBatch uploads its vertices.
enum class QuadUpload
{
    // Only when they differ from what the buffer holds, which costs a comparison and a copy of them each draw.
    // For quads that are mostly the same from one draw to the next, such as text.
    WhenChanged,

    // At every draw. For quads that change all the time, such as moving sprites.
    EveryDraw
};

// What TextRenderer and SpriteRenderer share: quads gathered over a frame and drawn all at once, in one draw call
// for each run of quads with the same texture, such as a font or a sprite atlas. Vertex is a quad corner's
// vertex, and Source what its texture comes from, which has bind(unit). The vertex and index buffers grow when a
// frame has more quads than they hold.
//
// A frame can draw more than once, such as to put a menu's sprites over text drawn earlier. Each draw of a frame
// goes to its own part of the vertex buffer, after the earlier draws' parts, so a draw never writes over vertices
// an earlier draw that the GPU hasn't finished yet still reads. Call begin_frame() at the start of each frame.
//
// INFO the upload choice, below, lets quads that rarely change, such as text, skip their upload, while ones that
// change every frame, such as moving sprites, don't pay for checking.
template <typename Vertex, typename Source>
class QuadBatch
{
public:
    // The vertex attributes are where Vertex's fields go in the shaders. The source of each run is bound to
    // texture_unit when it is drawn. A capacity of 0 counts as 1.
    QuadBatch(const std::span<const graphics::opengl::vertex_array_attribute> attributes, const graphics::opengl::GLuint texture_unit, const std::size_t capacity, const QuadUpload upload)
        : m_texture_unit(texture_unit)
        , m_upload(upload)
    {
        m_vertex_array.create();

        for (const graphics::opengl::vertex_array_attribute& attribute : attributes)
        {
            m_vertex_array.set_attribute(attribute);
        }

        reserve(std::max(capacity, std::size_t { 1 }));
    }

    ~QuadBatch()
    {
        m_vertex_array.destroy();
        m_vertex_buffer.destroy();
        m_index_buffer.destroy();
    }

    // It owns its buffers and vertex array, which can't be copied.
    QuadBatch(const QuadBatch&)            = delete;
    QuadBatch& operator=(const QuadBatch&) = delete;

    // Adds a quad with its texture from source: its corners top left, top right, bottom right, then bottom left.
    // The source must still be there at draw().
    void add(const Source& source, const std::array<Vertex, ScreenQuads::VERTICES_PER_QUAD>& corners)
    {
        // A new run when the source changes.
        if (m_runs.empty() || m_runs.back().source != &source)
        {
            m_runs.push_back({ .source = &source, .first_quad = m_vertices.size() / ScreenQuads::VERTICES_PER_QUAD });
        }

        ++m_runs.back().quads;

        m_vertices.insert(m_vertices.end(), corners.begin(), corners.end());
    }

    [[nodiscard]] bool empty() const
    {
        return m_vertices.empty();
    }

    // The next draw goes to the start of the vertex buffer again.
    void begin_frame()
    {
        m_frame_quads = 0;
        m_frame_draws = 0;
    }

    // Draws everything added since the last draw, in the order it was added, and starts over. The shader program
    // and what it reads besides the vertices and textures, such as its projection, must already be set.
    void draw()
    {
        if (!m_vertices.empty())
        {
            const std::size_t first_quad = m_frame_quads;
            const std::size_t quads      = m_vertices.size() / ScreenQuads::VERTICES_PER_QUAD;

            reserve(first_quad + quads);
            upload(first_quad);

            m_vertex_array.bind();

            for (const run& run : m_runs)
            {
                run.source->bind(m_texture_unit);

                graphics::opengl::Commands::draw_elements(graphics::opengl::command_primitive::triangles, static_cast<graphics::opengl::GLint>((first_quad + run.first_quad) * ScreenQuads::INDICES_PER_QUAD), static_cast<graphics::opengl::GLsize>(run.quads * ScreenQuads::INDICES_PER_QUAD));
            }

            m_frame_quads += quads;
            ++m_frame_draws;
        }

        m_vertices.clear();
        m_runs.clear();
    }

private:
    // Quads one after the other with the same source, so they are drawn together.
    struct run
    {
        const Source* source     { };
        std::size_t   first_quad { };
        std::size_t   quads      { };
    };

    // What one draw of a frame has in the vertex buffer: its vertices, from first_quad on, or none when another
    // draw has written over them.
    struct uploaded_draw
    {
        std::size_t         first_quad { };
        std::vector<Vertex> vertices;
    };

    // Puts the vertices added since the last draw in the vertex buffer, from first_quad on.
    void upload(const std::size_t first_quad)
    {
        const auto offset = static_cast<graphics::opengl::GLintptr>(first_quad * ScreenQuads::VERTICES_PER_QUAD * sizeof(Vertex));

        if (m_upload == QuadUpload::EveryDraw)
        {
            m_vertex_buffer.upload(std::as_bytes(std::span { m_vertices }), offset);

            return;
        }

        if (m_uploaded.size() <= m_frame_draws)
        {
            m_uploaded.resize(m_frame_draws + 1);
        }

        // Quads that are the same as what this draw last uploaded, in the same place, are already in the buffer.
        uploaded_draw& uploaded = m_uploaded[m_frame_draws];

        if (uploaded.first_quad == first_quad && uploaded.vertices.size() == m_vertices.size() && std::memcmp(uploaded.vertices.data(), m_vertices.data(), m_vertices.size() * sizeof(Vertex)) == 0)
        {
            return;
        }

        m_vertex_buffer.upload(std::as_bytes(std::span { m_vertices }), offset);

        uploaded.first_quad = first_quad;
        uploaded.vertices   = m_vertices;

        forget_later_draws(first_quad + m_vertices.size() / ScreenQuads::VERTICES_PER_QUAD);
    }

    // Forgets what the draws after this one uploaded in earlier frames where this one, which ends at end_quad, has
    // written over it. They may not draw again for many frames, such as a closed menu's, and would then skip their
    // upload over another draw's vertices.
    void forget_later_draws(const std::size_t end_quad)
    {
        for (uploaded_draw& later : m_uploaded | std::views::drop(m_frame_draws + 1))
        {
            if (later.first_quad < end_quad)
            {
                later.vertices.clear();
            }
        }
    }

    // Makes the buffers hold at least this many quads, doubling their size until they do.
    void reserve(const std::size_t quads)
    {
        if (quads <= m_capacity)
        {
            return;
        }

        std::size_t capacity = std::max(m_capacity, std::size_t { 1 });

        while (capacity < quads)
        {
            capacity *= 2;
        }

        // A buffer's storage can't grow, so the old buffers are deleted and bigger ones made. Deleting a buffer
        // that was never made does nothing.
        m_vertex_buffer.destroy();
        m_index_buffer.destroy();

        m_vertex_buffer.create();
        m_vertex_buffer.allocate(static_cast<graphics::opengl::GLsizeptr>(capacity * ScreenQuads::VERTICES_PER_QUAD * sizeof(Vertex)), graphics::opengl::buffer_flags::dynamic);

        m_index_buffer.create();
        m_index_buffer.allocate(std::as_bytes(std::span<const std::uint32_t> { ScreenQuads::indices(capacity) }), graphics::opengl::buffer_flags::none);

        m_vertex_array.attach_vertices_buffer(m_vertex_buffer, sizeof(Vertex));
        m_vertex_array.attach_elements_buffer(m_index_buffer);

        m_capacity = capacity;

        // The new buffer holds nothing yet.
        m_uploaded.clear();
    }

    graphics::opengl::GLuint m_texture_unit { };
    QuadUpload               m_upload       { };

    // What has been added since the last draw.
    std::vector<Vertex> m_vertices;
    std::vector<run>    m_runs;

    // What each draw of a frame, by its place in the frame, last uploaded and is still in the vertex buffer, to skip
    // uploading the same vertices again. Only kept for WhenChanged.
    std::vector<uploaded_draw> m_uploaded;

    // How many quads and draws this frame has drawn so far.
    std::size_t m_frame_quads { };
    std::size_t m_frame_draws { };

    // How many quads the buffers hold.
    std::size_t m_capacity { };

    // Made again, larger, when a frame has more quads than they hold.
    graphics::opengl::Buffer m_vertex_buffer; // TODO rename this to vertices_buffer
    graphics::opengl::Buffer m_index_buffer;  // TODO rename this to elements_buffer

    graphics::opengl::VertexArray m_vertex_array;
};
