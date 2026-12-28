#pragma once

#include "control.hpp"
#include "font_atlas.hpp"
#include "sprite_atlas.hpp"
#include "text_layout.hpp"
#include "math/colors.hpp"

// A control that shows a sprite, such as a logo or an icon, with a text on it if it has one, such as the result on
// a blank ribbon or the number on a badge.
//
// The sprite is drawn at its own size, never stretched: in a larger space it is centred.
class Picture : public Control
{
public:
    // The atlas, font and color of a picture, which many pictures can share.
    struct style
    {
        // The atlas the sprites are in, which must outlive the picture, like the font.
        const SpriteAtlas* atlas { };

        // The text's font. Only a picture with a text needs one.
        const FontAtlas* font { };

        // In linear color, like the text renderer's.
        core::rgb text_color { math::colors::white };
    };

    struct settings
    {
        // The sprite's name in the atlas.
        std::string sprite;

        // Empty for none. It doesn't count in the picture's size, so one larger than the sprite reaches past it.
        std::string text;

        // The point of the sprite the text is centred on, from (0, 0) at its top left corner to (1, 1) at its bottom
        // right one, such as the middle of a ribbon's band when its tails hang lower.
        core::vec2 text_centre { 0.5f, 0.5f };
    };

    // Throws if the style has no atlas, the atlas has no sprite with the name, or there is a text but no font.
    Picture(const settings& settings, const style& style);

    // The sprite's size.
    [[nodiscard]] core::vec2 preferred_size() const override;

    // Shows another sprite of the atlas, by its name. Throws if there is none.
    void set_sprite(std::string_view sprite);

    // Shows another text, or none if it is empty. Throws if there is a text but no font.
    void set_text(std::string_view text);

    // In linear color.
    void set_text_color(const core::rgb& color);

    // Changes the text's font, which must outlive the picture, or takes it away with null. Throws if there is a text but
    // no font.
    void set_font(const FontAtlas* font);

    // The point of the sprite the text is centred on, as in settings.
    void set_text_centre(const core::vec2& text_centre);

protected:
    void add_sprites(SpriteRenderer& renderer) const override;
    void add_text(TextRenderer& renderer) const override;

private:
    // The style's atlas. Throws if there is none.
    [[nodiscard]] static const SpriteAtlas& atlas_of(const style& style);

    // Where the sprite's top left corner goes, on whole pixels.
    [[nodiscard]] core::vec2 sprite_corner() const;

    style      m_style;
    core::vec2 m_text_centre { };

    // In the style's atlas.
    const SpriteAtlas::sprite* m_sprite { };

    // Nothing without a text.
    std::optional<TextLayout> m_text;
};
