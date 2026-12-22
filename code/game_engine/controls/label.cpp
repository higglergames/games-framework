#include "label.hpp"

Label::Label(const settings& settings, const style& style)
    : m_settings(settings)
    , m_style(style)
    , m_layout(font_of(style), settings.text, settings.alignment)
{
}

core::vec2 Label::preferred_size() const
{
    return
    {
        std::max(std::ceil(m_layout.size().x), m_settings.minimum_size.x),
        std::max(std::ceil(m_layout.size().y), m_settings.minimum_size.y)
    };
}

void Label::draw_text(TextRenderer& renderer) const
{
    // Text wider than the label starts at its left edge, whatever the alignment.
    const float space = std::max(size().x - m_layout.size().x, 0.0f);

    float left = position().x;

    switch (m_settings.alignment)
    {
        case text_alignment::left:   break;
        case text_alignment::centre: left += space / 2.0f; break;
        case text_alignment::right:  left += space;        break;
    }

    // On whole pixels, so the glyphs stay sharp.
    const float top = position().y + std::max(size().y - m_layout.size().y, 0.0f) / 2.0f;

    renderer.add(m_layout, { std::round(left), std::round(top) }, m_style.color);
}

void Label::set_text(const std::string_view text)
{
    m_settings.text = text;
    m_layout.set_text(text);
}

const FontAtlas& Label::font_of(const style& style)
{
    if (style.font == nullptr)
    {
        throw std::runtime_error("A label needs a font");
    }

    return *style.font;
}
