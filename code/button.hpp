#pragma once

#include "control.hpp"
#include "core/rgb.hpp"
#include "font_atlas.hpp"
#include "sprite_atlas.hpp"

// How a button looks at the moment.
enum class ButtonState
{
    // The mouse is elsewhere.
    Normal,

    // The mouse is over it, or it is held down with the mouse moved off, ready to click if the mouse comes back.
    Hovered,

    // The left mouse button went down on it and is still down, with the mouse over it.
    Pressed
};

// A control with a label that does something when it is clicked: the left mouse button pressed and released over
// it. Moving off before releasing cancels the click, as with buttons everywhere.
//
// It is drawn with a sprite for each state, nine-sliced to its size, and its label centred on it.
class Button : public Control
{
public:
    // The sprites, font and colors of a button, which many buttons can share.
    struct style
    {
        // The atlas the sprites are in, which must outlive the button, like the font.
        const SpriteAtlas*         atlas   { };
        const SpriteAtlas::sprite* normal  { };
        const SpriteAtlas::sprite* hovered { };
        const SpriteAtlas::sprite* pressed { };

        // How many pixels in from each side the sprites' corners reach, which keep their size when the button
        // is larger or smaller.
        float border { 8.0f };

        // The label's font. Without one, the button has no label.
        const FontAtlas* font { };

        // In linear color, like the text renderer's.
        core::rgb label_color { 1.0f, 1.0f, 1.0f };

        // The space between the label and the button's edges, across and down, in pixels.
        math::vec2 padding { 16.0f, 8.0f };

        // How far the label moves while pressed, so the button looks pushed in.
        math::vec2 pressed_offset { 0.0f, 1.0f };
    };

    struct settings
    {
        std::string label;

        // The smallest size it takes, in pixels. It grows to fit a longer label.
        math::vec2 minimum_size { 120.0f, 36.0f };
    };

    // Throws if the style is missing its atlas or a sprite.
    Button(const settings& settings, const style& style);

    [[nodiscard]] math::vec2 preferred_size() const override;

    void update(const platform::WindowInput& input) override;

    [[nodiscard]] bool has_mouse() const override;

    void draw_sprites(const SpriteRenderer& renderer) const override;
    void draw_text(const TextRenderer& renderer) const override;

    // Whether it was clicked at the last update.
    [[nodiscard]] bool clicked() const;

    [[nodiscard]] ButtonState state() const;

    void set_label(std::string label);

private:
    settings m_settings;
    style    m_style;

    // Over the button at the last update.
    bool m_hovered { };

    // The left mouse button went down on the button and hasn't been released since.
    bool m_held { };

    bool m_clicked { };
};
