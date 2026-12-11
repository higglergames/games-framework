#include "clickable.hpp"

void Clickable::update(const platform::WindowInput& input)
{
    // A mouse button held down since before the mouse came over the control is dragging something else, such as
    // the camera, which the control leaves alone.
    const bool mouse_free = m_held || !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left);

    const std::optional<core::vec2> mouse = mouse_position(input);

    m_hovered = mouse_free && mouse && contains(*mouse);
    m_clicked = false;

    // Losing focus or the mouse capture lets go of the button without the user releasing it, such as pressing
    // Alt+Tab while holding a button down, so the control is let go without a click.
    if (input.were_mouse_buttons_cancelled())
    {
        m_held = false;
    }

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

void Clickable::cancel_input()
{
    m_hovered = false;
    m_held    = false;
    m_clicked = false;
}

bool Clickable::clicked() const
{
    return m_clicked;
}

ClickState Clickable::state() const
{
    if (m_hovered)
    {
        return m_held ? ClickState::Pressed : ClickState::Hovered;
    }

    // Held with the mouse moved off it looks as it will once released there, so letting go changes nothing.
    return ClickState::Normal;
}
