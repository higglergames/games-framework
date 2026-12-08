#include "button.hpp"

Button::Button(const settings& settings, const style& style)
    : m_settings(settings)
    , m_style(style)
{
    if (style.normal == nullptr || style.hovered == nullptr || style.pressed == nullptr)
    {
        throw std::runtime_error(std::format("The button '{}' needs a sprite for each state", settings.label));
    }
}

bool Button::update(const platform::WindowInput& input)
{
    // A mouse button held down since before the mouse came over the button is dragging something else, such as
    // the camera, which the button leaves alone.
    const bool mouse_free = m_held || !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left);

    // The mouse is on the pixel's centre.
    m_hovered = mouse_free && input.has_mouse_position() && contains({ static_cast<float>(input.mouse_x()) + 0.5f, static_cast<float>(input.mouse_y()) + 0.5f });

    if (m_hovered && input.was_mouse_button_pressed(platform::MouseButton::Left))
    {
        m_held = true;
    }

    // Released this frame: a click if the mouse is still over the button.
    if (m_held && !input.is_mouse_button_down(platform::MouseButton::Left))
    {
        m_held = false;

        return m_hovered;
    }

    return false;
}

bool Button::has_mouse() const
{
    return m_hovered || m_held;
}

ButtonState Button::state() const
{
    if (m_held && m_hovered)
    {
        return ButtonState::Pressed;
    }

    return has_mouse() ? ButtonState::Hovered : ButtonState::Normal;
}

bool Button::contains(const math::vec2& point) const
{
    const math::vec2& position = m_settings.position;
    const math::vec2& size     = m_settings.size;

    return point.x >= position.x && point.y >= position.y && point.x < position.x + size.x && point.y < position.y + size.y;
}

void Button::set_label(std::string label)
{
    m_settings.label = std::move(label);
}

void Button::set_position(const math::vec2& position)
{
    m_settings.position = position;
}

void Button::draw(const SpriteRenderer& renderer, const SpriteAtlas& atlas) const
{
    const SpriteAtlas::sprite* sprite { };

    switch (state())
    {
        case ButtonState::Normal:  sprite = m_style.normal;  break;
        case ButtonState::Hovered: sprite = m_style.hovered; break;
        case ButtonState::Pressed: sprite = m_style.pressed; break;
    }

    renderer.draw_sliced(atlas, *sprite, m_settings.position, m_settings.size, m_style.border);
}

void Button::draw_label(const TextRenderer& renderer, const FontAtlas& font) const
{
    const math::vec2 label_size = TextRenderer::measure(font, m_settings.label);

    // Centred, on whole pixels so the glyphs stay sharp.
    math::vec2 position
    {
        std::round(m_settings.position.x + (m_settings.size.x - label_size.x) / 2.0f),
        std::round(m_settings.position.y + (m_settings.size.y - label_size.y) / 2.0f)
    };

    if (state() == ButtonState::Pressed)
    {
        position = position + m_style.pressed_offset;
    }

    renderer.draw(font, m_settings.label, position, m_style.label_color);
}
