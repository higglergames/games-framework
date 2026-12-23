#include "text_renderer.hpp"

constexpr graphics::opengl::GLuint POSITION_LOCATION           = 0;
constexpr graphics::opengl::GLuint TEXTURE_COORDINATE_LOCATION = 1;
constexpr graphics::opengl::GLuint COLOR_LOCATION              = 2;
constexpr graphics::opengl::GLuint OPACITY_LOCATION            = 3;

TextRenderer::TextRenderer(const settings& settings)
    : m_glyphs(std::array
        {
            graphics::opengl::vertex_array_attribute { .location = POSITION_LOCATION, .components = 2, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(text_vertex, position) },
            graphics::opengl::vertex_array_attribute { .location = TEXTURE_COORDINATE_LOCATION, .components = 2, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(text_vertex, texture_coordinate) },
            graphics::opengl::vertex_array_attribute { .location = COLOR_LOCATION, .components = 3, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(text_vertex, color) },
            graphics::opengl::vertex_array_attribute { .location = OPACITY_LOCATION, .components = 1, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(text_vertex, opacity) }
        },
        ShaderBindings::FONT_ATLAS_UNIT, settings.glyph_capacity, QuadUpload::WhenChanged)
    , m_text_buffer(ShaderBindings::TEXT_BLOCK)
{
}

void TextRenderer::set_viewport_size(const int width, const int height, const float interface_scale)
{
    // Only here, as it changes only with the size or scale, rather than with every draw.
    m_text_buffer.set({ .projection = ScreenQuads::projection(static_cast<float>(width) / interface_scale, static_cast<float>(height) / interface_scale) });

    m_interface_scale = interface_scale;
}

void TextRenderer::set_transform(const interface_transform& transform)
{
    m_transform = transform;
}

const interface_transform& TextRenderer::transform() const
{
    return m_transform;
}

void TextRenderer::add(const TextLayout& layout, const core::vec2& position, const math::rgb& color)
{
    if (layout.quads().empty())
    {
        return;
    }

    const core::vec2 rounded { std::round(position.x * m_interface_scale) / m_interface_scale, std::round(position.y * m_interface_scale) / m_interface_scale };
    const core::vec2 origin = m_transform.keeps_place() ? rounded : position;

    for (const TextLayout::glyph_quad& quad : layout.quads())
    {
        const core::vec2 minimum = origin + quad.minimum;
        const core::vec2 maximum = origin + quad.maximum;

        m_glyphs.add(layout.font(),
        {
            text_vertex { .position = m_transform.apply(minimum),                  .texture_coordinate = quad.texture_minimum, .color = color, .opacity = m_transform.opacity },
            text_vertex { .position = m_transform.apply({ maximum.x, minimum.y }), .texture_coordinate = { quad.texture_maximum.x, quad.texture_minimum.y }, .color = color, .opacity = m_transform.opacity },
            text_vertex { .position = m_transform.apply(maximum),                  .texture_coordinate = quad.texture_maximum, .color = color, .opacity = m_transform.opacity },
            text_vertex { .position = m_transform.apply({ minimum.x, maximum.y }), .texture_coordinate = { quad.texture_minimum.x, quad.texture_maximum.y }, .color = color, .opacity = m_transform.opacity }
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
