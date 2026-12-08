#include "label.hpp"

Label::Label(const FontAtlas& font, const settings& settings)
    : m_settings(settings)
    , m_layout(font, settings.text)
{
}

math::vec2 Label::preferred_size() const
{
    return { std::ceil(m_layout.size().x), std::ceil(m_layout.size().y) };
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

    renderer.add(m_layout, { left, position().y }, m_settings.color);
}

void Label::set_text(const std::string_view text)
{
    m_layout.set_text(text);
}
