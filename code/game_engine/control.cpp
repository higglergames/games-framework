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

void Control::update(const platform::WindowInput&)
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

void Control::draw_sprites(const SpriteRenderer&) const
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

std::optional<core::vec2> Control::mouse_position(const platform::WindowInput& input)
{
    if (!input.has_mouse_position())
    {
        return std::nullopt;
    }

    return core::vec2 { static_cast<float>(input.mouse_x()) + 0.5f, static_cast<float>(input.mouse_y()) + 0.5f };
}
