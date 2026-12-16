#include "label.hpp"

Label::Label(const FontAtlas& font, const settings& settings)
    : m_settings(settings)
    , m_layout(font, settings.text)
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
    const float space = size().x - m_layout.size().x;

    float left = position().x;

    switch (m_settings.alignment)
    {
        case TextAlignment::Left:   break;
        case TextAlignment::Centre: left += space / 2.0f; break;
        case TextAlignment::Right:  left += space;        break;
    }

    // On whole pixels, so the glyphs stay sharp.
    const float top = position().y + std::max(size().y - m_layout.size().y, 0.0f) / 2.0f;

    renderer.add(m_layout, { std::round(left), std::round(top) }, m_settings.color);
}

void Label::set_text(const std::string_view text)
{
    m_settings.text = text;
    m_layout.set_text(text);
}
