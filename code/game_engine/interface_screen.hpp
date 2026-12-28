#pragma once

#include "controls/control.hpp"

// A screen of an InterfaceLayout, such as a menu: its controls, each placed on the window where the interface file puts
// it. The game finds the controls it needs by name, once, and uses them as any others:
//
//     m_easy_button = &screen.find<Button>("easy");
class InterfaceScreen
{
public:
    // Where a control directly in the screen goes: its pivot at a share of the window, plus an offset in interface
    // pixels.
    struct placement
    {
        core::vec2 at     { 0.5f, 0.5f };
        core::vec2 pivot  { 0.5f, 0.5f };
        core::vec2 offset { };
    };

    // A control directly in the screen.
    struct placed_control
    {
        std::unique_ptr<Control> control;
        placement                place;
    };

    // Every control taken out of a screen, to put back in another arrangement.
    struct released_controls
    {
        // By the name they had, each group without the controls in it.
        std::map<std::string, std::unique_ptr<Control>, std::less<>> named;

        // Those the game itself added to the screen.
        std::vector<placed_control> placed_by_game;

        // Those the game itself added to a group, by the group's name.
        std::map<std::string, std::vector<std::unique_ptr<Control>>, std::less<>> added_by_game;
    };

    explicit InterfaceScreen(std::string name);

    // Controls are found by reference, so the screen stays where it is made.
    InterfaceScreen(const InterfaceScreen&)            = delete;
    InterfaceScreen& operator=(const InterfaceScreen&) = delete;

    // Adds a control directly in the screen, such as one of the game's own. Later ones are drawn over earlier ones.
    void add(std::unique_ptr<Control> control, const placement& placement);

    // Gives a control from the interface file its name in the screen, for InterfaceLayout. The game's own have none.
    void set_name(std::string name, Control& control);

    // The control with the name, which stays there as long as the screen. Throws if there is none, or it isn't a T, such
    // as a Button. Find them all when the game starts, so a mistake in the file shows then.
    template <typename T>
    [[nodiscard]] T& find(const std::string_view name) const
    {
        T* const control = dynamic_cast<T*>(&find_control(name));

        if (control == nullptr)
        {
            throw std::runtime_error(std::format("The control '{}' in the screen '{}' isn't a {}", name, m_name, typeid(T).name()));
        }

        return *control;
    }

    // The names of the controls the game has found, so it may keep references to them.
    [[nodiscard]] const std::vector<std::string>& found_names() const;

    // Takes every control out, for InterfaceLayout::reload. Not while the screen updates.
    [[nodiscard]] released_controls release();

    // Places the controls on the window, whose size is in interface pixels, then updates them. Call it every frame
    // while the screen shows, before drawing it.
    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed, const core::vec2& window_size);

    // Whether the mouse is on one of its controls, or one takes the keyboard, as in Control.
    [[nodiscard]] bool has_mouse() const;
    [[nodiscard]] bool has_keyboard() const;

    // Forgets the mouse, as in Control, such as when the screen stops showing.
    void cancel_input();

    void draw_sprites(SpriteRenderer& renderer) const;
    void draw_text(TextRenderer& renderer) const;

private:
    // Throws if there is none. The control counts as found.
    [[nodiscard]] Control& find_control(std::string_view name) const;

    std::string m_name;

    std::vector<placed_control> m_controls;

    std::map<std::string, Control*, std::less<>> m_names;

    // As found_names() gives them.
    mutable std::vector<std::string> m_found;

    // Whether an update has placed the controls since they were put in.
    bool m_placed { };
};
