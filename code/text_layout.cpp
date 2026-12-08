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

const math::vec2& TextLayout::size() const
{
    return m_size;
}

std::span<const TextLayout::glyph_quad> TextLayout::quads() const
{
    return m_quads;
}

void TextLayout::lay_out()
{
    m_quads.clear();

    // The pen moves along the baseline, from the top left corner. Glyphs start on whole pixels, so they line up
    // with the screen's pixels as they did when they were filled, as long as the text is drawn on whole pixels.
    math::vec2 pen { 0.0f, m_font.ascent() };

    float widest = 0.0f;
    int   lines  = 1;

    for (const char32_t character : Utf8::decode(m_text))
    {
        if (character == U'\n')
        {
            widest = std::max(widest, pen.x);
            pen    = { 0.0f, pen.y + m_font.line_height() };
            ++lines;
            continue;
        }

        const FontAtlas::glyph_image& image = m_font.glyph_for(character);

        if (image.width > 0)
        {
            const math::vec2 minimum { std::round(pen.x) + static_cast<float>(image.left), std::round(pen.y) + static_cast<float>(image.top) };

            m_quads.push_back(
            {
                .minimum         = minimum,
                .maximum         = minimum + math::vec2 { static_cast<float>(image.width), static_cast<float>(image.height) },
                .texture_minimum = image.texture_minimum,
                .texture_maximum = image.texture_maximum
            });
        }

        pen.x += image.advance;
    }

    m_size = { std::max(widest, pen.x), static_cast<float>(lines) * m_font.line_height() };
}
