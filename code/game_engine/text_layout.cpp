#include "text_layout.hpp"

#include "utf8.hpp"

namespace
{
    // How many spaces apart the tab stops are, from the start of the line.
    constexpr float TAB_STOP_SPACES = 4.0f;
}

TextLayout::TextLayout(const FontAtlas& font, const std::string_view text, const text_alignment alignment)
    : m_font(&font)
    , m_text(text)
    , m_alignment(alignment)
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

void TextLayout::set_font(const FontAtlas& font)
{
    if (&font == m_font)
    {
        return;
    }

    m_font = &font;
    lay_out();
}

void TextLayout::set_alignment(const text_alignment alignment)
{
    if (alignment == m_alignment)
    {
        return;
    }

    m_alignment = alignment;
    lay_out();
}

const std::string& TextLayout::text() const
{
    return m_text;
}

const FontAtlas& TextLayout::font() const
{
    return *m_font;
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
    if (m_font->serial() != m_font_serial)
    {
        lay_out();
    }
}

void TextLayout::lay_out() const
{
    m_quads.clear();
    m_font_serial = m_font->serial();

    // Laid out in the atlas's pixels, then turned into interface pixels.
    const float scale        = m_font->interface_scale();
    const float to_interface = 1.0f / scale;
    const float line_height  = m_font->line_height() * scale;

    // The pen moves along the baseline, from the top left corner. Glyphs start on whole pixels, so they line up
    // with the screen's pixels as they did when they were filled, as long as the text is drawn on whole pixels.
    core::vec2 pen { 0.0f, m_font->ascent() * scale };

    // Each line's width, and where its quads start, to move them across once the widest line is known.
    std::vector<float>       line_widths;
    std::vector<std::size_t> line_starts { 0 };

    const float tab_stop = TAB_STOP_SPACES * m_font->glyph_for(U' ').advance;

    for (const char32_t character : Utf8::decode(m_text))
    {
        if (character == U'\n')
        {
            line_widths.push_back(pen.x);
            line_starts.push_back(m_quads.size());
            pen = { 0.0f, pen.y + line_height };
            continue;
        }

        // Windows line endings are \r\n, and the \n alone ends the line.
        if (character == U'\r')
        {
            continue;
        }

        // A tab moves the pen to the next tab stop, and draws nothing.
        if (character == U'\t')
        {
            pen.x = tab_stop > 0.0f ? (std::floor(pen.x / tab_stop) + 1.0f) * tab_stop : pen.x;
            continue;
        }

        const FontAtlas::glyph_image& image = m_font->glyph_for(character);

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

    line_widths.push_back(pen.x);

    const float widest = std::ranges::max(line_widths);

    if (m_alignment != text_alignment::left)
    {
        line_starts.push_back(m_quads.size());

        for (std::size_t line = 0; line < line_widths.size(); ++line)
        {
            const float space = widest - line_widths[line];

            // In whole pixels of the atlas, so the glyphs stay on the screen's pixels.
            const float offset = std::round(m_alignment == text_alignment::centre ? space / 2.0f : space) * to_interface;

            for (std::size_t index = line_starts[line]; index < line_starts[line + 1]; ++index)
            {
                m_quads[index].minimum.x += offset;
                m_quads[index].maximum.x += offset;
            }
        }
    }

    m_size = core::vec2 { widest, static_cast<float>(line_widths.size()) * line_height } * to_interface;
}
