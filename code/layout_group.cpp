#include "layout_group.hpp"

LayoutGroup::LayoutGroup(const settings& settings)
    : m_settings(settings)
{
}

math::vec2 LayoutGroup::preferred_size() const
{
    float total_along   = 0.0f;
    float widest_across = 0.0f;

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        const math::vec2 size = control->preferred_size();

        total_along  += along(size);
        widest_across = std::max(widest_across, across(size));
    }

    if (m_controls.size() > 1)
    {
        total_along += m_settings.spacing * static_cast<float>(m_controls.size() - 1);
    }

    return from_along_and_across(total_along, widest_across) + m_settings.padding * 2.0f;
}

void LayoutGroup::arrange(const math::vec2& position, const math::vec2& size)
{
    Control::arrange(position, size);

    const math::vec2 inside_corner = position + m_settings.padding;
    const float      inside_across = across(size - m_settings.padding * 2.0f);

    float next_along = 0.0f;

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        const math::vec2 preferred = control->preferred_size();

        const float control_along  = along(preferred);
        const float control_across = m_settings.alignment == LayoutAlignment::Stretch ? inside_across : std::min(across(preferred), inside_across);

        float offset_across = 0.0f;

        switch (m_settings.alignment)
        {
            case LayoutAlignment::Start:
            case LayoutAlignment::Stretch: break;
            case LayoutAlignment::Centre:  offset_across = (inside_across - control_across) / 2.0f; break;
            case LayoutAlignment::End:     offset_across = inside_across - control_across;          break;
        }

        // On whole pixels, so sprites and text stay sharp.
        const math::vec2 offset = from_along_and_across(next_along, std::round(offset_across));

        control->arrange(inside_corner + offset, from_along_and_across(control_along, control_across));

        next_along += control_along + m_settings.spacing;
    }
}

void LayoutGroup::update(const platform::WindowInput& input)
{
    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->update(input);
    }

    const std::optional<math::vec2> mouse = mouse_position(input);

    // Like a button, the panel leaves alone drags that started elsewhere, such as the camera's.
    const bool mouse_free = !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left) || (m_hovered && input.any_mouse_button_down());

    m_hovered = m_settings.background != nullptr && mouse_free && mouse && contains(*mouse);
}

bool LayoutGroup::has_mouse() const
{
    return m_hovered || std::ranges::any_of(m_controls, [](const std::unique_ptr<Control>& control) { return control->has_mouse(); });
}

void LayoutGroup::cancel_input()
{
    m_hovered = false;

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->cancel_input();
    }
}

bool LayoutGroup::has_keyboard() const
{
    return std::ranges::any_of(m_controls, [](const std::unique_ptr<Control>& control) { return control->has_keyboard(); });
}

void LayoutGroup::draw_sprites(const SpriteRenderer& renderer) const
{
    if (m_settings.atlas != nullptr && m_settings.background != nullptr)
    {
        renderer.draw_sliced(*m_settings.atlas, *m_settings.background, position(), size(), m_settings.border);
    }

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->draw_sprites(renderer);
    }
}

void LayoutGroup::draw_text(TextRenderer& renderer) const
{
    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->draw_text(renderer);
    }
}

float LayoutGroup::along(const math::vec2& size) const
{
    return m_settings.direction == LayoutDirection::Horizontal ? size.x : size.y;
}

float LayoutGroup::across(const math::vec2& size) const
{
    return m_settings.direction == LayoutDirection::Horizontal ? size.y : size.x;
}

math::vec2 LayoutGroup::from_along_and_across(const float along, const float across) const
{
    return m_settings.direction == LayoutDirection::Horizontal ? math::vec2 { along, across } : math::vec2 { across, along };
}
