#include "button.hpp"

Button::Button(const settings& settings, const style& style)
    : m_settings(settings)
    , m_style(style)
{
    if (style.atlas == nullptr || style.normal == nullptr || style.hovered == nullptr || style.pressed == nullptr)
    {
        throw std::runtime_error(std::format("The button '{}' needs an atlas and a sprite for each state", settings.label));
    }
}

math::vec2 Button::preferred_size() const
{
    if (m_style.font == nullptr)
    {
        return m_settings.minimum_size;
    }

    const math::vec2 label_size = TextRenderer::measure(*m_style.font, m_settings.label);

    return
    {
        std::max(m_settings.minimum_size.x, std::ceil(label_size.x) + 2.0f * m_style.padding.x),
        std::max(m_settings.minimum_size.y, std::ceil(label_size.y) + 2.0f * m_style.padding.y)
    };
}

void Button::update(const platform::WindowInput& input)
{
    // A mouse button held down since before the mouse came over the button is dragging something else, such as
    // the camera, which the button leaves alone.
    const bool mouse_free = m_held || !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left);

    const std::optional<math::vec2> mouse = mouse_position(input);

    m_hovered = mouse_free && mouse && contains(*mouse);
    m_clicked = false;

    if (m_hovered && input.was_mouse_button_pressed(platform::MouseButton::Left))
    {
        m_held = true;
    }

    // Released this frame: a click if the mouse is still over the button.
    if (m_held && !input.is_mouse_button_down(platform::MouseButton::Left))
    {
        m_held    = false;
        m_clicked = m_hovered;
    }
}

bool Button::has_mouse() const
{
    return m_hovered || m_held;
}

void Button::draw_sprites(const SpriteRenderer& renderer) const
{
    const SpriteAtlas::sprite* sprite { };

    switch (state())
    {
        case ButtonState::Normal:  sprite = m_style.normal;  break;
        case ButtonState::Hovered: sprite = m_style.hovered; break;
        case ButtonState::Pressed: sprite = m_style.pressed; break;
    }

    renderer.draw_sliced(*m_style.atlas, *sprite, position(), size(), m_style.border);
}

void Button::draw_text(const TextRenderer& renderer) const
{
    if (m_style.font == nullptr)
    {
        return;
    }

    const math::vec2 label_size = TextRenderer::measure(*m_style.font, m_settings.label);

    // Centred, on whole pixels so the glyphs stay sharp.
    math::vec2 label_position
    {
        std::round(position().x + (size().x - label_size.x) / 2.0f),
        std::round(position().y + (size().y - label_size.y) / 2.0f)
    };

    if (state() == ButtonState::Pressed)
    {
        label_position = label_position + m_style.pressed_offset;
    }

    renderer.draw(*m_style.font, m_settings.label, label_position, m_style.label_color);
}

bool Button::clicked() const
{
    return m_clicked;
}

ButtonState Button::state() const
{
    if (m_held && m_hovered)
    {
        return ButtonState::Pressed;
    }

    return has_mouse() ? ButtonState::Hovered : ButtonState::Normal;
}

void Button::set_label(std::string label)
{
    m_settings.label = std::move(label);
}
