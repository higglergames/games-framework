#pragma once

#include "control.hpp"
#include "sprite_atlas.hpp"

// Which way a layout group lines its controls up.
enum class layout_direction
{
    horizontal,
    vertical
};

// Where a layout group puts each control across its direction: up and down for a horizontal group, left and
// right for a vertical one.
enum class layout_alignment
{
    start,
    centre,
    end,

    stretch
};

// A control that holds other controls and lines them up in a row or a column, each at its preferred size along
// the direction, with space between them and around them. Groups can hold groups, such as rows of buttons in a
// column. It can draw a nine-sliced sprite behind them, as a panel.
//
// Changing what a control shows can change its size, so arrange or place the outermost group again before
// drawing, such as every frame.
class LayoutGroup : public Control
{
public:
    struct settings
    {
        layout_direction direction { layout_direction::vertical };
        layout_alignment alignment { layout_alignment::start };

        // Between neighbouring controls, in pixels.
        float spacing { 8.0f };

        // Between the controls and the group's edges, across and down, in pixels.
        core::vec2 padding { };

        // Drawn behind the controls, nine-sliced to the group's size, if both are set. The atlas must outlive
        // the group.
        const SpriteAtlas*         atlas      { };
        const SpriteAtlas::sprite* background { };

        // How many pixels in from each side the background's corners reach.
        float border { 8.0f };

        // Whether the keyboard moves a focus through its focusable controls, those in groups inside it too, so
        // they can be used without the mouse, such as in a menu. Tab and Shift + Tab, Down and Up, and Right and
        // Left move it to the next and the previous one, going round. The focused control uses the keys it
        // knows first, such as Enter on a button or Right on a slider. Nothing has the focus until one of those
        // is pressed. Only for the outermost group, and not while a control takes the keyboard, such as a text
        // field.
        bool keyboard_focus { };
    };

    explicit LayoutGroup(const settings& settings);

    // Makes a control of type T from the arguments at the end of the group and returns it, so its owner can use
    // it, such as checking whether a button was clicked. The group owns it, and it stays where it is until the
    // group goes. A control's action may add one while the group updates: it updates from the next update.
    template <typename T, typename... Arguments>
    T& add(Arguments&&... arguments)
    {
        auto control = std::make_unique<T>(std::forward<Arguments>(arguments)...);
        T&   added   = *control;

        add(std::move(control));

        return added;
    }

    // Puts a control made elsewhere at the end of the group, which owns it from then on.
    void add(std::unique_ptr<Control> control);

    // Takes every control out of the group, in order, such as to put them back in another order. Not while the group
    // updates.
    [[nodiscard]] std::vector<std::unique_ptr<Control>> release_controls();

    // Changes how it lines its controls up and what is behind them. Arrange or place it again after.
    void set_settings(const settings& settings);

    [[nodiscard]] core::vec2 preferred_size() const override;

    // Places the controls inside, one after the other from the top left corner, inside the padding.
    void arrange(const core::vec2& position, const core::vec2& size) override;

    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed) override;

    // When the group has a background, the mouse anywhere on it counts, so clicks on the panel between its
    // controls don't fall through to the scene.
    [[nodiscard]] bool has_mouse() const override;

    // Also takes the keyboard focus away.
    void cancel_input() override;

    void collect_focusable(std::vector<Control*>& controls) override;

    // Whether any of its controls takes the keyboard.
    [[nodiscard]] bool has_keyboard() const override;

protected:
    void add_sprites(SpriteRenderer& renderer) const override;
    void add_text(TextRenderer& renderer) const override;

private:
    // How far along the direction, and across it, a size reaches.
    [[nodiscard]] float along(const core::vec2& size) const;
    [[nodiscard]] float across(const core::vec2& size) const;

    // A size or position from how far it reaches along the direction and across it.
    [[nodiscard]] core::vec2 from_along_and_across(float along, float across) const;

    // Moves the focus by the keys pressed or repeating at the last update, or lets the focused control use them.
    // Enter and Space only count when pressed, not while they repeat.
    void move_focus(const platform::WindowInput& input);

    // Gives the focus to the control, or to none.
    void focus(Control* control);

    // Whether it has a background to draw, which needs both the atlas and the sprite. Only then does the mouse
    // on it count, so a panel that isn't drawn doesn't catch clicks either.
    [[nodiscard]] bool has_background() const;

    settings m_settings;

    std::vector<std::unique_ptr<Control>> m_controls;

    // On the background at the last update.
    bool m_hovered { };

    // The control with the keyboard focus, if keyboard_focus is on.
    Control* m_focused { };

    // Kept between frames, so finding the focusable controls doesn't allocate each time.
    std::vector<Control*> m_focusable;
};
