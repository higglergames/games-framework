#include "clickable.hpp"

void Clickable::update(const platform::WindowInput& input)
{
    // A mouse button held down since before the mouse came over the control is dragging something else, such as
    // the camera, which the control leaves alone.
    const bool mouse_free = m_held || !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left);

    const std::optional<math::vec2> mouse = mouse_position(input);

    m_hovered = mouse_free && mouse && contains(*mouse);
    m_clicked = false;

    if (m_hovered && input.was_mouse_button_pressed(platform::MouseButton::Left))
    {
        m_held = true;
    }

    // Released this frame: a click if the mouse is still over the control.
    if (m_held && !input.is_mouse_button_down(platform::MouseButton::Left))
    {
        m_held    = false;
        m_clicked = m_hovered;
    }

    if (m_clicked)
    {
        on_clicked();

        for (const std::function<void()>& action : m_click_actions)
        {
            action();
        }
    }
}

void Clickable::on_click(std::function<void()> action)
{
    if (action)
    {
        m_click_actions.push_back(std::move(action));
    }
}

void Clickable::on_clicked()
{
}

bool Clickable::has_mouse() const
{
    return m_hovered || m_held;
}

bool Clickable::clicked() const
{
    return m_clicked;
}

ClickState Clickable::state() const
{
    if (m_held && m_hovered)
    {
        return ClickState::Pressed;
    }

    return has_mouse() ? ClickState::Hovered : ClickState::Normal;
}
