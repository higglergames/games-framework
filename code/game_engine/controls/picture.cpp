#include "picture.hpp"

Picture::Picture(const settings& settings, const style& style)
    : m_style(style)
    , m_text_centre(settings.text_centre)
    , m_sprite(&atlas_of(style).find(settings.sprite))
{
    set_text(settings.text);
}

core::vec2 Picture::preferred_size() const
{
    return { static_cast<float>(m_sprite->width), static_cast<float>(m_sprite->height) };
}

void Picture::add_sprites(SpriteRenderer& renderer) const
{
    renderer.add(*m_style.atlas, *m_sprite, { .position = sprite_corner(), .pivot = { 0.0f, 0.0f } });
}

void Picture::add_text(TextRenderer& renderer) const
{
    if (!m_text)
    {
        return;
    }

    const core::vec2 corner      = sprite_corner();
    const core::vec2 sprite_size = preferred_size();

    // On whole pixels, so the glyphs stay sharp.
    const core::vec2 text_position
    {
        std::round(corner.x + sprite_size.x * m_text_centre.x - m_text->size().x / 2.0f),
        std::round(corner.y + sprite_size.y * m_text_centre.y - m_text->size().y / 2.0f)
    };

    renderer.add(*m_text, text_position, m_style.text_color);
}

void Picture::set_sprite(const std::string_view sprite)
{
    m_sprite = &m_style.atlas->find(sprite);
}

void Picture::set_text(const std::string_view text)
{
    if (text.empty())
    {
        m_text.reset();
        return;
    }

    if (m_style.font == nullptr)
    {
        throw std::runtime_error(std::format("A picture needs a font to show the text '{}'", text));
    }

    if (m_text)
    {
        m_text->set_text(text);
    }
    else
    {
        m_text.emplace(*m_style.font, text, text_alignment::centre);
    }
}

void Picture::set_text_color(const math::rgb& color)
{
    m_style.text_color = color;
}

void Picture::set_font(const FontAtlas* const font)
{
    if (m_text)
    {
        if (font == nullptr)
        {
            throw std::runtime_error(std::format("A picture needs a font to show the text '{}'", m_text->text()));
        }

        m_text->set_font(*font);
    }

    m_style.font = font;
}

void Picture::set_text_centre(const core::vec2& text_centre)
{
    m_text_centre = text_centre;
}

const SpriteAtlas& Picture::atlas_of(const style& style)
{
    if (style.atlas == nullptr)
    {
        throw std::runtime_error("A picture needs an atlas");
    }

    return *style.atlas;
}

core::vec2 Picture::sprite_corner() const
{
    const core::vec2 space = size() - preferred_size();

    return { std::round(position().x + space.x / 2.0f), std::round(position().y + space.y / 2.0f) };
}
