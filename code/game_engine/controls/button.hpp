#pragma once

#include "clickable.hpp"
#include "font_atlas.hpp"
#include "sprite_atlas.hpp"
#include "text_layout.hpp"
#include "core/colors.hpp"

// A control with a label that does something when it is clicked, as Clickable says.
//
// It is drawn with a sprite for each state, nine-sliced to its size, and its label centred on it.
class Button final : public Clickable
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
        core::rgb label_color { core::colors::white };

        // The space between the label and the button's edges, across and down, in pixels.
        core::vec2 padding { 16.0f, 8.0f };

        // How far the label moves while pressed, so the button looks pushed in.
        core::vec2 pressed_offset { 0.0f, 1.0f };
    };

    struct settings
    {
        std::string label;

        // The smallest size it takes, in pixels. It grows to fit a longer label.
        core::vec2 minimum_size { 120.0f, 36.0f };
    };

    // Throws if the style is missing its atlas or a sprite.
    Button(const settings& settings, const style& style);

    [[nodiscard]] core::vec2 preferred_size() const override;

    void set_label(std::string_view label);

    // Changes its sprites, font and colors. Throws if the style is missing its atlas or a sprite.
    void set_style(const style& style);

    void set_minimum_size(const core::vec2& minimum_size);

private:
    void add_sprites(SpriteRenderer& renderer) const override;
    void add_text(TextRenderer& renderer) const override;

    settings m_settings;
    style    m_style;

    // The label laid out in the style's font, if there is one.
    std::optional<TextLayout> m_label;
};
