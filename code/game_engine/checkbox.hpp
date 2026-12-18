#pragma once

#include "clickable.hpp"
#include "font_atlas.hpp"
#include "sprite_atlas.hpp"
#include "text_layout.hpp"
#include "core/rgb.hpp"

// A control that is on or off, shown as a box that is ticked or not, with a label beside it. Clicking the box or
// the label switches it, as Clickable says.
class Checkbox : public Clickable
{
public:
    // The sprites, font and colors of a checkbox, which many checkboxes can share.
    struct style
    {
        // The atlas the sprites are in, which must outlive the checkbox, like the font. The box is drawn at the
        // size of its sprites, which must all be the same size, from the one for its state, with the mouse over it
        // or not.
        const SpriteAtlas*         atlas             { };
        const SpriteAtlas::sprite* unchecked         { };
        const SpriteAtlas::sprite* unchecked_hovered { };
        const SpriteAtlas::sprite* checked           { };
        const SpriteAtlas::sprite* checked_hovered   { };

        // The label's font. Without one, the checkbox has no label.
        const FontAtlas* font { };

        // In linear color, like the text renderer's.
        core::rgb label_color { 1.0f, 1.0f, 1.0f };

        // Between the box and the label, in pixels.
        float spacing { 8.0f };
    };

    struct settings
    {
        std::string label;

        bool checked { };
    };

    // Throws if the style is missing its atlas or a sprite, or its sprites aren't all the same size.
    Checkbox(const settings& settings, const style& style);

    [[nodiscard]] core::vec2 preferred_size() const override;

    void draw_sprites(SpriteRenderer& renderer) const override;
    void draw_text(TextRenderer& renderer) const override;

    [[nodiscard]] bool checked() const;

    // Whether it was switched by a click at the last update.
    [[nodiscard]] bool toggled() const;

    // Switches it without a click, which toggled() doesn't report.
    void set_checked(bool checked);

    void set_label(std::string_view label);

protected:
    // Switches it, before its click actions run, so they see the new state.
    void on_clicked() override;

private:
    // The box's size, from its sprites.
    [[nodiscard]] core::vec2 box_size() const;

    settings m_settings;
    style    m_style;

    // The label laid out in the style's font, if there is one.
    std::optional<TextLayout> m_label;
};
