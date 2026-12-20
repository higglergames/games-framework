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
            m_vertex_array.attribute(attribute);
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

    // Draws everything added since the last draw, in the order it was added, and starts over. The shader program
    // and what it reads besides the vertices and textures, such as its projection, must already be set.
    void draw()
    {
        if (!m_vertices.empty())
        {
            reserve(m_vertices.size() / ScreenQuads::VERTICES_PER_QUAD);

            if (m_upload == QuadUpload::EveryDraw)
            {
                m_vertex_buffer.update(std::as_bytes(std::span { m_vertices }), 0);
            }
            // Quads that didn't change since the last draw are already in the buffer.
            else if (m_vertices.size() != m_uploaded.size() || std::memcmp(m_vertices.data(), m_uploaded.data(), m_vertices.size() * sizeof(Vertex)) != 0)
            {
                m_vertex_buffer.update(std::as_bytes(std::span { m_vertices }), 0);
                m_uploaded = m_vertices;
            }

            m_vertex_array.bind();

            for (const run& run : m_runs)
            {
                run.source->bind(m_texture_unit);

                graphics::opengl::Commands::draw_elements(graphics::opengl::command_primitive::triangles, static_cast<graphics::opengl::GLint>(run.first_quad * ScreenQuads::INDICES_PER_QUAD), static_cast<graphics::opengl::GLsize>(run.quads * ScreenQuads::INDICES_PER_QUAD));
            }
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
        m_vertex_buffer.storage(std::vector<std::byte>(capacity * ScreenQuads::VERTICES_PER_QUAD * sizeof(Vertex)), graphics::opengl::buffer_storage::dynamic);

        m_index_buffer.create();
        m_index_buffer.storage(std::as_bytes(std::span<const std::uint32_t> { ScreenQuads::indices(capacity) }), graphics::opengl::buffer_storage { });

        m_vertex_array.vertices_buffer(m_vertex_buffer, sizeof(Vertex));
        m_vertex_array.elements_buffer(m_index_buffer);

        m_capacity = capacity;

        // The new buffer holds nothing yet.
        m_uploaded.clear();
    }

    graphics::opengl::GLuint m_texture_unit { };
    QuadUpload               m_upload       { };

    // What has been added since the last draw.
    std::vector<Vertex> m_vertices;
    std::vector<run>    m_runs;

    // What the vertex buffer holds, to skip uploading the same vertices again. Only kept for WhenChanged.
    std::vector<Vertex> m_uploaded;

    // How many quads the buffers hold.
    std::size_t m_capacity { };

    // Made again, larger, when a frame has more quads than they hold.
    graphics::opengl::Buffer m_vertex_buffer;
    graphics::opengl::Buffer m_index_buffer;

    graphics::opengl::VertexArray m_vertex_array;
};
