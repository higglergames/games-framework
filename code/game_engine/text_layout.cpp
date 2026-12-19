#include "text_layout.hpp"

#include "utf8.hpp"

TextLayout::TextLayout(const FontAtlas& font, const std::string_view text)
    : m_font(font)
    , m_text(text)
{
    lay_out();
}

void TextLayout::set_text(const std::string_view text)
{
    if (text == m_text)
    {
        return;
    }

    m_text = text;
    lay_out();
}

const std::string& TextLayout::text() const
{
    return m_text;
}

const FontAtlas& TextLayout::font() const
{
    return m_font;
}

const core::vec2& TextLayout::size() const
{
    follow_font();

    return m_size;
}

std::span<const TextLayout::glyph_quad> TextLayout::quads() const
{
    follow_font();

    return m_quads;
}

void TextLayout::follow_font() const
{
    if (m_font.serial() != m_font_serial)
    {
        lay_out();
    }
}

void TextLayout::lay_out() const
{
    m_quads.clear();
    m_font_serial = m_font.serial();

    // Laid out in the atlas's pixels, then turned into interface pixels.
    const float scale        = m_font.display_scale();
    const float to_interface = 1.0f / scale;
    const float line_height  = m_font.line_height() * scale;

    // The pen moves along the baseline, from the top left corner. Glyphs start on whole pixels, so they line up
    // with the screen's pixels as they did when they were filled, as long as the text is drawn on whole pixels.
    core::vec2 pen { 0.0f, m_font.ascent() * scale };

    float widest = 0.0f;
    int   lines  = 1;

    for (const char32_t character : Utf8::decode(m_text))
    {
        if (character == U'\n')
        {
            widest = std::max(widest, pen.x);
            pen    = { 0.0f, pen.y + line_height };
            ++lines;
            continue;
        }

        const FontAtlas::glyph_image& image = m_font.glyph_for(character);

        if (image.width > 0)
        {
            const core::vec2 minimum { std::round(pen.x) + static_cast<float>(image.left), std::round(pen.y) + static_cast<float>(image.top) };

            const core::vec2 maximum = minimum + core::vec2 { static_cast<float>(image.width), static_cast<float>(image.height) };

            m_quads.push_back(
            {
                .minimum         = minimum * to_interface,
                .maximum         = maximum * to_interface,
                .texture_minimum = image.texture_minimum,
                .texture_maximum = image.texture_maximum
            });
        }

        pen.x += image.advance;
    }

    m_size = core::vec2 { std::max(widest, pen.x), static_cast<float>(lines) * line_height } * to_interface;
}
