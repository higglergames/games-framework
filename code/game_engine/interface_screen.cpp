#include "interface_screen.hpp"

#include "controls/layout_group.hpp"

InterfaceScreen::InterfaceScreen(std::string name)
    : m_name(std::move(name))
{
}

void InterfaceScreen::add(std::unique_ptr<Control> control, const placement& placement)
{
    m_controls.push_back({ .control = std::move(control), .place = placement });
}

void InterfaceScreen::set_name(std::string name, Control& control)
{
    const bool is_new = m_names.try_emplace(std::move(name), &control).second;

    assert(is_new && "a name is used once in a screen");
    static_cast<void>(is_new);
}

const std::vector<std::string>& InterfaceScreen::found_names() const
{
    return m_found;
}

InterfaceScreen::released_controls InterfaceScreen::release()
{
    released_controls released;

    // Every control in the screen, and in its groups, whose own end up empty.
    std::vector<std::pair<std::string, std::unique_ptr<Control>>> taken;

    // Takes the control if it has a name, or leaves it if it is the game's own.
    const auto take_named = [&](std::unique_ptr<Control>& control)
    {
        const auto named = std::ranges::find(m_names, control.get(), [](const auto& entry) { return entry.second; });

        if (named == m_names.end())
        {
            return false;
        }

        taken.emplace_back(named->first, std::move(control));

        return true;
    };

    for (placed_control& placed : m_controls)
    {
        if (!take_named(placed.control))
        {
            released.placed_by_game.push_back(std::move(placed));
        }
    }

    // By index, as the list grows with the controls in each group.
    for (std::size_t index = 0; index < taken.size(); ++index)
    {
        if (LayoutGroup* const group = dynamic_cast<LayoutGroup*>(taken[index].second.get()); group != nullptr)
        {
            const std::string name = taken[index].first;

            for (std::unique_ptr<Control>& control : group->release_controls())
            {
                if (!take_named(control))
                {
                    released.added_by_game[name].push_back(std::move(control));
                }
            }
        }
    }

    for (auto& [name, control] : taken)
    {
        released.named.emplace(std::move(name), std::move(control));
    }

    m_controls.clear();
    m_names.clear();
    m_placed = false;

    return released;
}

void InterfaceScreen::update(const platform::WindowInput& input, const std::chrono::duration<float> elapsed, const core::vec2& window_size)
{
    // All of them first, so an action of one finds the others in place.
    for (const placed_control& placed : m_controls)
    {
        const placement& place = placed.place;

        placed.control->place(core::vec2 { window_size.x * place.at.x, window_size.y * place.at.y } + place.offset, place.pivot);
    }

    m_placed = true;

    for (const placed_control& placed : m_controls)
    {
        placed.control->update(input, elapsed);
    }
}

bool InterfaceScreen::has_mouse() const
{
    return std::ranges::any_of(m_controls, [](const placed_control& placed) { return placed.control->has_mouse(); });
}

bool InterfaceScreen::has_keyboard() const
{
    return std::ranges::any_of(m_controls, [](const placed_control& placed) { return placed.control->has_keyboard(); });
}

void InterfaceScreen::cancel_input()
{
    for (const placed_control& placed : m_controls)
    {
        placed.control->cancel_input();
    }
}

void InterfaceScreen::draw_sprites(SpriteRenderer& renderer) const
{
    assert(m_placed && "a screen is updated before it is drawn");

    for (const placed_control& placed : m_controls)
    {
        placed.control->draw_sprites(renderer);
    }
}

void InterfaceScreen::draw_text(TextRenderer& renderer) const
{
    assert(m_placed && "a screen is updated before it is drawn");

    for (const placed_control& placed : m_controls)
    {
        placed.control->draw_text(renderer);
    }
}

Control& InterfaceScreen::find_control(const std::string_view name) const
{
    const auto found = m_names.find(name);

    if (found == m_names.end())
    {
        throw std::runtime_error(std::format("The screen '{}' has no control named '{}'", m_name, name));
    }

    if (!std::ranges::contains(m_found, name))
    {
        m_found.emplace_back(name);
    }

    return *found->second;
}
