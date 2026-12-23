#include "button.hpp"

Button::Button(const settings& settings, const style& style)
    : m_settings(settings)
{
    set_style(style);
}

void Button::set_style(const style& style)
{
    if (style.atlas == nullptr || style.normal == nullptr || style.hovered == nullptr || style.pressed == nullptr)
    {
        throw std::runtime_error(std::format("The button '{}' needs an atlas and a sprite for each state", m_settings.label));
    }

    m_style = style;

    if (style.font == nullptr)
    {
        m_label.reset();
    }
    else if (m_label)
    {
        m_label->set_font(*style.font);
    }
    else
    {
        m_label.emplace(*style.font, m_settings.label, text_alignment::left);
    }
}

core::vec2 Button::preferred_size() const
{
    if (!m_label)
    {
        return m_settings.minimum_size;
    }

    const core::vec2& label_size = m_label->size();

    return
    {
        std::max(m_settings.minimum_size.x, std::ceil(label_size.x) + 2.0f * m_style.padding.x),
        std::max(m_settings.minimum_size.y, std::ceil(label_size.y) + 2.0f * m_style.padding.y)
    };
}

void Button::add_sprites(SpriteRenderer& renderer) const
{
    const SpriteAtlas::sprite* sprite { };

    switch (state())
    {
        case ClickState::Normal:  sprite = m_style.normal;  break;
        case ClickState::Hovered: sprite = m_style.hovered; break;
        case ClickState::Pressed: sprite = m_style.pressed; break;
    }

    renderer.add_sliced(*m_style.atlas, *sprite, position(), size(), m_style.border);
}

void Button::add_text(TextRenderer& renderer) const
{
    if (!m_label)
    {
        return;
    }

    const core::vec2& label_size = m_label->size();

    // Centred, on whole pixels so the glyphs stay sharp.
    core::vec2 label_position
    {
        std::round(position().x + (size().x - label_size.x) / 2.0f),
        std::round(position().y + (size().y - label_size.y) / 2.0f)
    };

    if (state() == ClickState::Pressed)
    {
        label_position = label_position + m_style.pressed_offset;
    }

    renderer.add(*m_label, label_position, m_style.label_color);
}

void Button::set_minimum_size(const core::vec2& minimum_size)
{
    m_settings.minimum_size = minimum_size;
}

void Button::set_label(const std::string_view label)
{
    m_settings.label = label;

    if (m_label)
    {
        m_label->set_text(label);
    }
}
