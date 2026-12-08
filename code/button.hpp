#pragma once

#include "core/rgb.hpp"
#include "font_atlas.hpp"
#include "mathematics/vec2.hpp"
#include "platforms/window_input.hpp"
#include "sprite_atlas.hpp"
#include "sprite_renderer.hpp"
#include "text_renderer.hpp"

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

// A rectangle on the screen with a label that does something when it is clicked: the left mouse button pressed
// and released over it. Moving off before releasing cancels the click, as with buttons everywhere.
//
// It is drawn with a sprite for each state, nine-sliced to its size, and its label centred on it.
class Button
{
public:
    // The sprites and colors of a button, which many buttons can share.
    struct style
    {
        // Sprites of one atlas, which must outlive the button.
        const SpriteAtlas::sprite* normal  { };
        const SpriteAtlas::sprite* hovered { };
        const SpriteAtlas::sprite* pressed { };

        // How many pixels in from each side the sprites' corners reach, which keep their size when the button
        // is larger or smaller.
        float border { 8.0f };

        // In linear color, like the text renderer's.
        core::rgb label_color { 1.0f, 1.0f, 1.0f };

        // How far the label moves while pressed, so the button looks pushed in.
        math::vec2 pressed_offset { 0.0f, 1.0f };
    };

    struct settings
    {
        std::string label;

        // Its top left corner, in pixels from the window's top left corner.
        math::vec2 position;

        // In pixels.
        math::vec2 size { 120.0f, 36.0f };
    };

    // Throws if the style is missing a sprite.
    Button(const settings& settings, const style& style);

    // Follows the mouse and the left mouse button. Returns true on the frame the button is clicked. Call it
    // every frame, before anything else that uses the mouse, which should leave it alone while has_mouse() is
    // true.
    bool update(const platform::WindowInput& input);

    // Whether the mouse is over the button or holding it down, so a click there is meant for it. While a mouse
    // button pressed elsewhere is held, such as during a camera drag, the button ignores the mouse.
    [[nodiscard]] bool has_mouse() const;

    [[nodiscard]] ButtonState state() const;

    // Whether the point, in pixels from the window's top left corner, is on the button.
    [[nodiscard]] bool contains(const math::vec2& point) const;

    void set_label(std::string label);
    void set_position(const math::vec2& position);

    // Draws its sprite, with the sprite shaders in use. atlas holds the style's sprites.
    void draw(const SpriteRenderer& renderer, const SpriteAtlas& atlas) const;

    // Draws its label, with the text shaders in use. Kept apart from draw() so many buttons can be drawn with
    // one switch between the shaders.
    void draw_label(const TextRenderer& renderer, const FontAtlas& font) const;

private:
    settings m_settings;
    style    m_style;

    // Over the button at the last update.
    bool m_hovered { };

    // The left mouse button went down on the button and hasn't been released since.
    bool m_held { };
};
