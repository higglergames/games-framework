#include "clickable.hpp"

void Clickable::update(const platform::WindowInput& input, std::chrono::duration<float>)
{
    m_hovered = is_mouse_over(input, m_held);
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
        click();
    }
}

bool Clickable::focusable() const
{
    return true;
}

bool Clickable::use_key(const platform::Key key)
{
    // Once a frame at most, as with the mouse.
    if ((key != platform::Key::Enter && key != platform::Key::Space) || m_clicked)
    {
        return false;
    }

    m_clicked = true;

    click();

    return true;
}

void Clickable::click()
{
    on_clicked();

    // By index, over the actions there were when the click came: one may add another, which runs from the next
    // click. Each is copied before it runs, since adding to the list can move the one running.
    for (std::size_t index = 0, count = m_click_actions.size(); index < count; ++index)
    {
        const std::function<void()> action = m_click_actions[index];

        action();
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
    if (m_held)
    {
        return ClickState::Normal;
    }

    return focused() ? ClickState::Hovered : ClickState::Normal;
}
