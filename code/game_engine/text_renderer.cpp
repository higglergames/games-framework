#include "text_renderer.hpp"

constexpr graphics::opengl::GLuint POSITION_LOCATION           = 0;
constexpr graphics::opengl::GLuint TEXTURE_COORDINATE_LOCATION = 1;
constexpr graphics::opengl::GLuint COLOR_LOCATION              = 2;

TextRenderer::TextRenderer(const settings& settings)
    : m_glyphs(std::array
        {
            graphics::opengl::vertex_array_attribute { .location = POSITION_LOCATION, .components = 2, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(text_vertex, position) },
            graphics::opengl::vertex_array_attribute { .location = TEXTURE_COORDINATE_LOCATION, .components = 2, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(text_vertex, texture_coordinate) },
            graphics::opengl::vertex_array_attribute { .location = COLOR_LOCATION, .components = 3, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(text_vertex, color) }
        },
        ShaderBindings::FONT_ATLAS_UNIT, settings.glyph_capacity, QuadUpload::WhenChanged)
    , m_text_buffer(ShaderBindings::TEXT_BLOCK)
{
}

void TextRenderer::set_viewport_size(const int width, const int height, const float display_scale)
{
    // Only here, as it changes only with the size or scale, rather than with every draw.
    m_text_buffer.set({ .projection = ScreenQuads::projection(static_cast<float>(width) / display_scale, static_cast<float>(height) / display_scale) });

    m_display_scale = display_scale;
}

void TextRenderer::add(const TextLayout& layout, const core::vec2& position, const core::rgb& color)
{
    if (layout.quads().empty())
    {
        return;
    }

    const core::vec2 origin { std::round(position.x * m_display_scale) / m_display_scale, std::round(position.y * m_display_scale) / m_display_scale };

    for (const TextLayout::glyph_quad& quad : layout.quads())
    {
        const core::vec2 minimum = origin + quad.minimum;
        const core::vec2 maximum = origin + quad.maximum;

        m_glyphs.add(layout.font(),
        {
            text_vertex { .position = minimum,                  .texture_coordinate = quad.texture_minimum, .color = color },
            text_vertex { .position = { maximum.x, minimum.y }, .texture_coordinate = { quad.texture_maximum.x, quad.texture_minimum.y }, .color = color },
            text_vertex { .position = maximum,                  .texture_coordinate = quad.texture_maximum, .color = color },
            text_vertex { .position = { minimum.x, maximum.y }, .texture_coordinate = { quad.texture_minimum.x, quad.texture_maximum.y }, .color = color }
        });
    }
}

void TextRenderer::begin_frame()
{
    m_glyphs.begin_frame();
}

void TextRenderer::draw()
{
    m_glyphs.draw();
}
