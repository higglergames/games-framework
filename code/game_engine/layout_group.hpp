#pragma once

#include "control.hpp"
#include "sprite_atlas.hpp"

// Which way a layout group lines its controls up.
enum class LayoutDirection
{
    // Side by side, from left to right.
    Horizontal,

    // One above the other, from top to bottom.
    Vertical
};

// Where a layout group puts each control across its direction: up and down for a horizontal group, left and
// right for a vertical one.
enum class LayoutAlignment
{
    // At the top, or the left.
    Start,

    Centre,

    // At the bottom, or the right.
    End,

    // As tall, or as wide, as the group, such as buttons all the width of a vertical group.
    Stretch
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
        LayoutDirection direction { LayoutDirection::Vertical };
        LayoutAlignment alignment { LayoutAlignment::Start };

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
    };

    explicit LayoutGroup(const settings& settings);

    // Makes a control of type T from the arguments at the end of the group and returns it, so its owner can use
    // it, such as checking whether a button was clicked. The group owns it, and it stays where it is until the
    // group goes.
    template <typename T, typename... Arguments>
    T& add(Arguments&&... arguments)
    {
        auto control = std::make_unique<T>(std::forward<Arguments>(arguments)...);
        T&   added   = *control;

        m_controls.push_back(std::move(control));

        return added;
    }

    [[nodiscard]] core::vec2 preferred_size() const override;

    // Places the controls inside, one after the other from the top left corner, inside the padding.
    void arrange(const core::vec2& position, const core::vec2& size) override;

    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed) override;

    // When the group has a background, the mouse anywhere on it counts, so clicks on the panel between its
    // controls don't fall through to the scene.
    [[nodiscard]] bool has_mouse() const override;

    void cancel_input() override;

    // Whether any of its controls takes the keyboard.
    [[nodiscard]] bool has_keyboard() const override;

    void draw_sprites(SpriteRenderer& renderer) const override;
    void draw_text(TextRenderer& renderer) const override;

private:
    // How far along the direction, and across it, a size reaches.
    [[nodiscard]] float along(const core::vec2& size) const;
    [[nodiscard]] float across(const core::vec2& size) const;

    // A size or position from how far it reaches along the direction and across it.
    [[nodiscard]] core::vec2 from_along_and_across(float along, float across) const;

    // Whether it has a background to draw, which needs both the atlas and the sprite. Only then does the mouse
    // on it count, so a panel that isn't drawn doesn't catch clicks either.
    [[nodiscard]] bool has_background() const;

    settings m_settings;

    std::vector<std::unique_ptr<Control>> m_controls;

    // On the background at the last update.
    bool m_hovered { };
};
