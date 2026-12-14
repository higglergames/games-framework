#include "text_renderer.hpp"

#include "graphics/opengl/commands.hpp"

constexpr graphics::opengl::GLuint POSITION_LOCATION           = 0;
constexpr graphics::opengl::GLuint TEXTURE_COORDINATE_LOCATION = 1;
constexpr graphics::opengl::GLuint COLOR_LOCATION              = 2;

// Corners of a glyph's quad.
constexpr std::size_t VERTICES_PER_QUAD = 4;
constexpr std::size_t INDICES_PER_QUAD  = 6;

TextRenderer::TextRenderer(const OpenGLFunctions& opengl, const settings& settings)
    : m_opengl(opengl)
    , m_vertex_array(opengl)
    , m_text_buffer(opengl, ShaderBindings::TEXT_BLOCK)
{
    m_vertex_array.add_float_attribute(POSITION_LOCATION, 2, offsetof(text_vertex, position));
    m_vertex_array.add_float_attribute(TEXTURE_COORDINATE_LOCATION, 2, offsetof(text_vertex, texture_coordinate));
    m_vertex_array.add_float_attribute(COLOR_LOCATION, 3, offsetof(text_vertex, color));

    reserve(std::max(settings.glyph_capacity, std::size_t { 1 }));
}

void TextRenderer::set_viewport_size(const int width, const int height)
{
    // Pixels from the top left corner: y = 0 is the top edge and y = height the bottom one.
    m_projection = math::mat4::orthographic(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, -1.0f, 1.0f);
}

void TextRenderer::add(const TextLayout& layout, const core::vec2& position, const core::rgb& color)
{
    if (layout.quads().empty())
    {
        return;
    }

    // A new run when the font changes.
    if (m_runs.empty() || m_runs.back().font != &layout.font())
    {
        m_runs.push_back({ .font = &layout.font(), .first_glyph = m_vertices.size() / VERTICES_PER_QUAD });
    }

    m_runs.back().glyphs += layout.quads().size();

    const core::vec2 origin { std::round(position.x), std::round(position.y) };

    for (const TextLayout::glyph_quad& quad : layout.quads())
    {
        const core::vec2 minimum = origin + quad.minimum;
        const core::vec2 maximum = origin + quad.maximum;

        // Top left, top right, bottom right, bottom left.
        m_vertices.push_back({ .position = minimum,                  .texture_coordinate = quad.texture_minimum, .color = color });
        m_vertices.push_back({ .position = { maximum.x, minimum.y }, .texture_coordinate = { quad.texture_maximum.x, quad.texture_minimum.y }, .color = color });
        m_vertices.push_back({ .position = maximum,                  .texture_coordinate = quad.texture_maximum, .color = color });
        m_vertices.push_back({ .position = { minimum.x, maximum.y }, .texture_coordinate = { quad.texture_minimum.x, quad.texture_maximum.y }, .color = color });
    }
}

void TextRenderer::draw()
{
    if (!m_vertices.empty())
    {
        reserve(m_vertices.size() / VERTICES_PER_QUAD);

        // Text that didn't change since the last frame is already in the buffer.
        const bool same = m_vertices.size() == m_uploaded.size() && std::memcmp(m_vertices.data(), m_uploaded.data(), m_vertices.size() * sizeof(text_vertex)) == 0;

        if (!same)
        {
            m_vertex_buffer->update(std::as_bytes(std::span { m_vertices }));
            m_uploaded = m_vertices;
        }

        m_text_buffer.set({ .projection = m_projection });
        m_vertex_array.bind();

        for (const font_run& run : m_runs)
        {
            run.font->bind(ShaderBindings::FONT_ATLAS_UNIT);

            graphics::opengl::Commands::draw_elements(graphics::opengl::command_primitive::triangles, static_cast<graphics::opengl::GLint>(run.first_glyph * INDICES_PER_QUAD), static_cast<graphics::opengl::GLsize>(run.glyphs * INDICES_PER_QUAD));
        }
    }

    m_vertices.clear();
    m_runs.clear();
}

void TextRenderer::reserve(const std::size_t glyphs)
{
    if (glyphs <= m_capacity)
    {
        return;
    }

    std::size_t capacity = std::max(m_capacity, std::size_t { 1 });

    while (capacity < glyphs)
    {
        capacity *= 2;
    }

    m_vertex_buffer.emplace(m_opengl, std::vector<std::byte>(capacity * VERTICES_PER_QUAD * sizeof(text_vertex)), BufferStorage::Dynamic);
    m_index_buffer.emplace(m_opengl, std::as_bytes(std::span<const std::uint32_t> { quad_indices(capacity) }));

    m_vertex_array.set_vertex_buffer(*m_vertex_buffer, sizeof(text_vertex));
    m_vertex_array.set_index_buffer(*m_index_buffer);

    m_capacity = capacity;

    // The new buffer holds nothing yet.
    m_uploaded.clear();
}

std::vector<std::uint32_t> TextRenderer::quad_indices(const std::size_t quads)
{
    std::vector<std::uint32_t> indices;

    for (std::size_t quad = 0; quad < quads; ++quad)
    {
        const auto first = static_cast<std::uint32_t>(quad * VERTICES_PER_QUAD);

        // Top left, top right, bottom right, then bottom right, bottom left, top left.
        indices.insert(indices.end(), { first, first + 1, first + 2, first + 2, first + 3, first });
    }

    return indices;
}
