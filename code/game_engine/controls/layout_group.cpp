#include "layout_group.hpp"

LayoutGroup::LayoutGroup(const settings& settings)
    : m_settings(settings)
{
}

void LayoutGroup::add(std::unique_ptr<Control> control)
{
    control->set_group(this);

    m_controls.push_back(std::move(control));
}

std::vector<std::unique_ptr<Control>> LayoutGroup::release_controls()
{
    focus(nullptr);

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->set_group(nullptr);
    }

    return std::exchange(m_controls, { });
}

void LayoutGroup::set_settings(const settings& settings)
{
    m_settings = settings;

    if (!settings.keyboard_focus)
    {
        focus(nullptr);
    }
}

core::vec2 LayoutGroup::preferred_size() const
{
    float total_along   = 0.0f;
    float widest_across = 0.0f;

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        const core::vec2 size = control->preferred_size();

        total_along  += along(size);
        widest_across = std::max(widest_across, across(size));
    }

    if (m_controls.size() > 1)
    {
        total_along += m_settings.spacing * static_cast<float>(m_controls.size() - 1);
    }

    return from_along_and_across(total_along, widest_across) + m_settings.padding * 2.0f;
}

void LayoutGroup::arrange(const core::vec2& position, const core::vec2& size)
{
    Control::arrange(position, size);

    const core::vec2 inside_corner = position + m_settings.padding;
    const float      inside_across = across(size - m_settings.padding * 2.0f);

    float next_along = 0.0f;

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        const core::vec2 preferred = control->preferred_size();

        const float control_along  = along(preferred);
        const float control_across = m_settings.alignment == layout_alignment::stretch ? inside_across : std::min(across(preferred), inside_across);

        float offset_across = 0.0f;

        switch (m_settings.alignment)
        {
            case layout_alignment::start:
            case layout_alignment::stretch: break;
            case layout_alignment::centre:  offset_across = (inside_across - control_across) / 2.0f; break;
            case layout_alignment::end:     offset_across = inside_across - control_across;          break;
        }

        // Across on whole pixels from the padding's corner, so sprites and text stay sharp when the group's
        // position and padding are whole pixels too. Along the group, sizes and spacing that aren't whole pixels
        // still put the controls between pixels.
        const core::vec2 offset = from_along_and_across(next_along, std::round(offset_across));

        control->arrange(inside_corner + offset, from_along_and_across(control_along, control_across));

        next_along += control_along + m_settings.spacing;
    }
}

void LayoutGroup::update(const platform::WindowInput& input, const std::chrono::duration<float> elapsed)
{
    // By index, over the controls there were when it started: an action may add one, which updates from the
    // next update. The controls themselves stay where they are as the list grows.
    for (std::size_t index = 0, count = m_controls.size(); index < count; ++index)
    {
        m_controls[index]->update(input, elapsed);
    }

    // A button pressed on the panel keeps it, so a drag that starts on it doesn't also move the camera.
    m_hovered = has_background() && is_mouse_over(input, m_hovered);

    if (m_settings.keyboard_focus && !has_keyboard())
    {
        move_focus(input);
    }
}

void LayoutGroup::move_focus(const platform::WindowInput& input)
{
    // Shortcuts such as Alt + Enter are the game's.
    if (input.is_key_down(platform::Key::Alt) || input.is_key_down(platform::Key::Control))
    {
        return;
    }

    m_focusable.clear();
    collect_focusable(m_focusable);

    if (m_focusable.empty())
    {
        return;
    }

    for (const platform::keystroke& keystroke : input.keystrokes())
    {
        const platform::Key* key = std::get_if<platform::Key>(&keystroke);

        if (key == nullptr)
        {
            continue;
        }

        // Once per press, so holding one doesn't click a control again and again. The other keys repeat, such as
        // Right moving a slider.
        if ((*key == platform::Key::Enter || *key == platform::Key::Space) && !input.was_key_pressed(*key))
        {
            continue;
        }

        const bool tab = *key == platform::Key::Tab;

        if (m_focused != nullptr && !tab && m_focused->use_key(*key))
        {
            continue;
        }

        int direction = 0;

        if (tab)
        {
            direction = input.is_key_down(platform::Key::Shift) ? -1 : 1;
        }
        else if (*key == platform::Key::Down || *key == platform::Key::Right)
        {
            direction = 1;
        }
        else if (*key == platform::Key::Up || *key == platform::Key::Left)
        {
            direction = -1;
        }

        if (direction == 0)
        {
            continue;
        }

        const auto count   = static_cast<std::ptrdiff_t>(m_focusable.size());
        const auto current = std::ranges::find(m_focusable, m_focused);

        // From nothing, the first or the last.
        std::ptrdiff_t next = direction > 0 ? 0 : count - 1;

        if (current != m_focusable.end())
        {
            next = ((current - m_focusable.begin()) + direction + count) % count;
        }

        focus(m_focusable[static_cast<std::size_t>(next)]);
    }
}

void LayoutGroup::focus(Control* const control)
{
    if (m_focused != nullptr)
    {
        m_focused->set_focused(false);
    }

    m_focused = control;

    if (m_focused != nullptr)
    {
        m_focused->set_focused(true);
    }
}

void LayoutGroup::collect_focusable(std::vector<Control*>& controls)
{
    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->collect_focusable(controls);
    }
}

bool LayoutGroup::has_mouse() const
{
    return m_hovered || std::ranges::any_of(m_controls, [](const std::unique_ptr<Control>& control) { return control->has_mouse(); });
}

void LayoutGroup::cancel_input()
{
    m_hovered = false;

    focus(nullptr);

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->cancel_input();
    }
}

bool LayoutGroup::has_keyboard() const
{
    return std::ranges::any_of(m_controls, [](const std::unique_ptr<Control>& control) { return control->has_keyboard(); });
}

void LayoutGroup::add_sprites(SpriteRenderer& renderer) const
{
    if (has_background())
    {
        renderer.add_sliced(*m_settings.atlas, *m_settings.background, position(), size(), m_settings.border);
    }

    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->draw_sprites(renderer);
    }
}

void LayoutGroup::add_text(TextRenderer& renderer) const
{
    for (const std::unique_ptr<Control>& control : m_controls)
    {
        control->draw_text(renderer);
    }
}

float LayoutGroup::along(const core::vec2& size) const
{
    return m_settings.direction == layout_direction::horizontal ? size.x : size.y;
}

float LayoutGroup::across(const core::vec2& size) const
{
    return m_settings.direction == layout_direction::horizontal ? size.y : size.x;
}

core::vec2 LayoutGroup::from_along_and_across(const float along, const float across) const
{
    return m_settings.direction == layout_direction::horizontal ? core::vec2 { along, across } : core::vec2 { across, along };
}

bool LayoutGroup::has_background() const
{
    return m_settings.atlas != nullptr && m_settings.background != nullptr;
}
