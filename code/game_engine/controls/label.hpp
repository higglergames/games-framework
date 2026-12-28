#pragma once

#include "control.hpp"
#include "font_atlas.hpp"
#include "text_layout.hpp"
#include "math/colors.hpp"

// A control that shows text, on one line or more.
class Label final : public Control
{
public:
    // The font and color of a label, which many labels can share.
    struct style
    {
        // Must outlive the label.
        const FontAtlas* font { };

        // In linear color, like the text renderer's.
        core::rgb color { math::colors::white };
    };

    struct settings
    {
        std::string text;

        text_alignment alignment { text_alignment::left };

        // The smallest size it takes, in pixels, such as to keep a column of labels as wide as its widest text
        // will be, or a label as tall as the controls beside it. The text is centred down it.
        core::vec2 minimum_size { };
    };

    // Throws if the style has no font.
    Label(const settings& settings, const style& style);

    [[nodiscard]] core::vec2 preferred_size() const override;

    void set_text(std::string_view text);

    // Changes its font and color. Throws if the style has no font.
    void set_style(const style& style);

    void set_alignment(text_alignment alignment);
    void set_minimum_size(const core::vec2& minimum_size);

private:
    void add_text(TextRenderer& renderer) const override;

    // The style's font, checked before the layout is made with it. Throws if there is none.
    [[nodiscard]] static const FontAtlas& font_of(const style& style);

    settings   m_settings;
    style      m_style;
    TextLayout m_layout;
};
