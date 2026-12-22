#include "control.hpp"

void Control::arrange(const core::vec2& position, const core::vec2& size)
{
    m_position = position;
    m_size     = size;
}

void Control::place(const core::vec2& position)
{
    arrange(position, preferred_size());
}

void Control::update(const platform::WindowInput&, std::chrono::duration<float>)
{
}

bool Control::has_mouse() const
{
    return false;
}

void Control::cancel_input()
{
}

bool Control::has_keyboard() const
{
    return false;
}

bool Control::focusable() const
{
    return false;
}

void Control::collect_focusable(std::vector<Control*>& controls)
{
    if (focusable())
    {
        controls.push_back(this);
    }
}

bool Control::use_key(platform::Key)
{
    return false;
}

bool Control::focused() const
{
    return m_focused;
}

void Control::set_focused(const bool focused)
{
    m_focused = focused;
}

void Control::draw_sprites(SpriteRenderer&) const
{
}

void Control::draw_text(TextRenderer&) const
{
}

const core::vec2& Control::position() const
{
    return m_position;
}

const core::vec2& Control::size() const
{
    return m_size;
}

bool Control::contains(const core::vec2& point) const
{
    return point.x >= m_position.x && point.y >= m_position.y && point.x < m_position.x + m_size.x && point.y < m_position.y + m_size.y;
}

bool Control::is_mouse_over(const platform::WindowInput& input, const bool busy) const
{
    const bool mouse_free = busy || !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left);

    const std::optional<core::vec2> mouse = mouse_position(input);

    return mouse_free && mouse && contains(*mouse);
}

std::optional<core::vec2> Control::mouse_position(const platform::WindowInput& input)
{
    if (!input.has_mouse_position())
    {
        return std::nullopt;
    }

    const float scale = input.display_scale();

    return core::vec2 { (static_cast<float>(input.mouse_x()) + 0.5f) / scale, (static_cast<float>(input.mouse_y()) + 0.5f) / scale };
}
