#include "label.hpp"

Label::Label(const FontAtlas& font, const settings& settings)
    : m_font(font)
    , m_settings(settings)
{
}

math::vec2 Label::preferred_size() const
{
    const math::vec2 text_size = TextRenderer::measure(m_font, m_settings.text);

    return { std::ceil(text_size.x), std::ceil(text_size.y) };
}

void Label::draw_text(const TextRenderer& renderer) const
{
    const float space = size().x - TextRenderer::measure(m_font, m_settings.text).x;

    float left = position().x;

    switch (m_settings.alignment)
    {
        case TextAlignment::Left:   break;
        case TextAlignment::Centre: left += space / 2.0f; break;
        case TextAlignment::Right:  left += space;        break;
    }

    // On whole pixels, so the glyphs stay sharp.
    renderer.draw(m_font, m_settings.text, { std::round(left), std::round(position().y) }, m_settings.color);
}

void Label::set_text(std::string text)
{
    m_settings.text = std::move(text);
}
