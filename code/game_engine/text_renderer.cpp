#include "text_renderer.hpp"

#include "screen_quads.hpp"
#include "graphics/opengl/commands.hpp"

constexpr graphics::opengl::GLuint POSITION_LOCATION           = 0;
constexpr graphics::opengl::GLuint TEXTURE_COORDINATE_LOCATION = 1;
constexpr graphics::opengl::GLuint COLOR_LOCATION              = 2;

TextRenderer::TextRenderer(const OpenGLFunctions& opengl, const settings& settings)
    : m_opengl(opengl)
    , m_text_buffer(ShaderBindings::TEXT_BLOCK)
{
    m_vertex_array.create();

    m_vertex_array.attribute({ .location = POSITION_LOCATION, .components = 2, .type = graphics::opengl::vertex_array_attribute_type::float32, .offset = offsetof(text_vertex, position) });
    m_vertex_array.attribute({ .location = TEXTURE_COORDINATE_LOCATION, .components = 2, .type = graphics::opengl::vertex_array_attribute_type::float32, .offset = offsetof(text_vertex, texture_coordinate) });
    m_vertex_array.attribute({ .location = COLOR_LOCATION, .components = 3, .type = graphics::opengl::vertex_array_attribute_type::float32, .offset = offsetof(text_vertex, color) });

    reserve(std::max(settings.glyph_capacity, std::size_t { 1 }));
}

TextRenderer::~TextRenderer()
{
    m_vertex_array.destroy();
    m_vertex_buffer.destroy();
    m_index_buffer.destroy();
}

void TextRenderer::set_viewport_size(const int width, const int height, const float display_scale)
{
    m_projection = ScreenQuads::projection(static_cast<float>(width) / display_scale, static_cast<float>(height) / display_scale);

    m_display_scale = display_scale;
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
        m_runs.push_back({ .font = &layout.font(), .first_glyph = m_vertices.size() / ScreenQuads::VERTICES_PER_QUAD });
    }

    m_runs.back().glyphs += layout.quads().size();

    const core::vec2 origin { std::round(position.x * m_display_scale) / m_display_scale, std::round(position.y * m_display_scale) / m_display_scale };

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
        reserve(m_vertices.size() / ScreenQuads::VERTICES_PER_QUAD);

        // Text that didn't change since the last frame is already in the buffer.
        const bool same = m_vertices.size() == m_uploaded.size() && std::memcmp(m_vertices.data(), m_uploaded.data(), m_vertices.size() * sizeof(text_vertex)) == 0;

        if (!same)
        {
            m_vertex_buffer.update(std::as_bytes(std::span { m_vertices }), 0);
            m_uploaded = m_vertices;
        }

        m_text_buffer.set({ .projection = m_projection });
        m_vertex_array.bind();

        for (const font_run& run : m_runs)
        {
            run.font->bind(ShaderBindings::FONT_ATLAS_UNIT);

            graphics::opengl::Commands::draw_elements(graphics::opengl::command_primitive::triangles, static_cast<graphics::opengl::GLint>(run.first_glyph * ScreenQuads::INDICES_PER_QUAD), static_cast<graphics::opengl::GLsize>(run.glyphs * ScreenQuads::INDICES_PER_QUAD));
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

    // A buffer's storage can't grow, so the old buffers are deleted and bigger ones made. Deleting a buffer that
    // was never made does nothing.
    m_vertex_buffer.destroy();
    m_index_buffer.destroy();

    m_vertex_buffer.create();
    m_vertex_buffer.storage(std::vector<std::byte>(capacity * ScreenQuads::VERTICES_PER_QUAD * sizeof(text_vertex)), graphics::opengl::buffer_storage::dynamic);

    m_index_buffer.create();
    m_index_buffer.storage(std::as_bytes(std::span<const std::uint32_t> { ScreenQuads::indices(capacity) }), graphics::opengl::buffer_storage { });

    m_vertex_array.vertices_buffer(m_vertex_buffer, sizeof(text_vertex));
    m_vertex_array.elements_buffer(m_index_buffer);

    m_capacity = capacity;

    // The new buffer holds nothing yet.
    m_uploaded.clear();
}
