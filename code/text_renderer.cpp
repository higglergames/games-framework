#include "text_renderer.hpp"

#include "commands.hpp"

constexpr GLuint POSITION_LOCATION           = 0;
constexpr GLuint TEXTURE_COORDINATE_LOCATION = 1;

// The binding points in the text shaders' layout(binding = ...). The shadow map has unit 0.
constexpr GLuint TEXT_BINDING = 4;
constexpr GLuint ATLAS_UNIT   = 1;

// Corners of a glyph's quad.
constexpr std::size_t VERTICES_PER_QUAD = 4;
constexpr std::size_t INDICES_PER_QUAD  = 6;

constexpr char32_t REPLACEMENT_CHARACTER = 0xFFFD;

TextRenderer::TextRenderer(const OpenGLFunctions& opengl, const settings& settings)
    : m_settings(settings)
    , m_vertex_buffer(opengl, std::vector<std::byte>(settings.glyphs_per_draw * VERTICES_PER_QUAD * sizeof(text_vertex)), BufferStorage::Dynamic)
    , m_index_buffer(opengl, std::as_bytes(std::span<const std::uint32_t> { quad_indices(settings.glyphs_per_draw) }))
    , m_vertex_array(opengl)
    , m_text_buffer(opengl, TEXT_BINDING)
{
    m_vertex_array.set_vertex_buffer(m_vertex_buffer, sizeof(text_vertex));
    m_vertex_array.set_index_buffer(m_index_buffer);

    m_vertex_array.add_float_attribute(POSITION_LOCATION, 2, offsetof(text_vertex, position));
    m_vertex_array.add_float_attribute(TEXTURE_COORDINATE_LOCATION, 2, offsetof(text_vertex, texture_coordinate));
}

void TextRenderer::set_viewport_size(const int width, const int height)
{
    // Pixels from the top left corner: y = 0 is the top edge and y = height the bottom one.
    m_projection = math::mat4::orthographic(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, -1.0f, 1.0f);
}

void TextRenderer::draw(const FontAtlas& atlas, const std::string_view text, const math::vec2& position, const core::rgb& color) const
{
    std::vector<text_vertex> vertices;

    // The pen moves along the baseline. Glyphs start on whole pixels, so they line up with the screen's pixels
    // as they did when they were filled.
    math::vec2 pen { position.x, position.y + atlas.ascent() };

    for (const char32_t character : decode_utf8(text))
    {
        if (character == U'\n')
        {
            pen = { position.x, pen.y + atlas.line_height() };
            continue;
        }

        const FontAtlas::glyph_image& image = atlas.glyph_for(character);

        if (image.width > 0)
        {
            const float left   = std::round(pen.x) + static_cast<float>(image.left);
            const float top    = std::round(pen.y) + static_cast<float>(image.top);
            const float right  = left + static_cast<float>(image.width);
            const float bottom = top + static_cast<float>(image.height);

            const math::vec2& texture_minimum = image.texture_minimum;
            const math::vec2& texture_maximum = image.texture_maximum;

            vertices.push_back({ .position = { left, top },     .texture_coordinate = texture_minimum });
            vertices.push_back({ .position = { right, top },    .texture_coordinate = { texture_maximum.x, texture_minimum.y } });
            vertices.push_back({ .position = { right, bottom }, .texture_coordinate = texture_maximum });
            vertices.push_back({ .position = { left, bottom },  .texture_coordinate = { texture_minimum.x, texture_maximum.y } });
        }

        pen.x += image.advance;
    }

    m_text_buffer.set({ .projection = m_projection, .color = color });

    atlas.bind(ATLAS_UNIT);
    m_vertex_array.bind();

    const std::size_t vertices_per_draw = m_settings.glyphs_per_draw * VERTICES_PER_QUAD;

    for (std::size_t first = 0; first < vertices.size(); first += vertices_per_draw)
    {
        const std::size_t count = std::min(vertices_per_draw, vertices.size() - first);

        m_vertex_buffer.update(std::as_bytes(std::span { vertices }.subspan(first, count)));

        Commands::draw_indexed(Primitive::Triangles, static_cast<GLsizei>(count / VERTICES_PER_QUAD * INDICES_PER_QUAD));
    }
}

math::vec2 TextRenderer::measure(const FontAtlas& atlas, const std::string_view text)
{
    float widest     = 0.0f;
    float line_width = 0.0f;
    int   lines      = 1;

    for (const char32_t character : decode_utf8(text))
    {
        if (character == U'\n')
        {
            widest     = std::max(widest, line_width);
            line_width = 0.0f;
            ++lines;
            continue;
        }

        line_width += atlas.glyph_for(character).advance;
    }

    return { std::max(widest, line_width), static_cast<float>(lines) * atlas.line_height() };
}

std::u32string TextRenderer::decode_utf8(const std::string_view text)
{
    std::u32string characters;

    for (std::size_t index = 0; index < text.size(); )
    {
        const auto lead = static_cast<unsigned char>(text[index]);

        // The lead byte says how many bytes the character has, and holds its highest bits.
        std::size_t length    { };
        char32_t    character { };

        if (lead < 0x80)
        {
            length    = 1;
            character = lead;
        }
        else if ((lead & 0xE0) == 0xC0)
        {
            length    = 2;
            character = lead & 0x1F;
        }
        else if ((lead & 0xF0) == 0xE0)
        {
            length    = 3;
            character = lead & 0x0F;
        }
        else if ((lead & 0xF8) == 0xF0)
        {
            length    = 4;
            character = lead & 0x07;
        }
        else
        {
            characters.push_back(REPLACEMENT_CHARACTER);
            index += 1;
            continue;
        }

        // Each following byte starts with the bits 10 and holds 6 more bits.
        bool valid = index + length <= text.size();

        for (std::size_t offset = 1; valid && offset < length; ++offset)
        {
            const auto next = static_cast<unsigned char>(text[index + offset]);

            valid     = (next & 0xC0) == 0x80;
            character = character << 6 | (next & 0x3F);
        }

        characters.push_back(valid ? character : REPLACEMENT_CHARACTER);
        index += valid ? length : 1;
    }

    return characters;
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
