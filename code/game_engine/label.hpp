#pragma once

#include "control.hpp"
#include "font_atlas.hpp"
#include "text_layout.hpp"
#include "core/rgb.hpp"

// Where text goes across its control when the control is wider than the text.
enum class text_alignment
{
    left,
    centre,
    right
};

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
        core::rgb color { 1.0f, 1.0f, 1.0f };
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

    void draw_text(TextRenderer& renderer) const override;

    void set_text(std::string_view text);

private:
    // The style's font, checked before the layout is made with it. Throws if there is none.
    [[nodiscard]] static const FontAtlas& font_of(const style& style);

    settings   m_settings;
    style      m_style;
    TextLayout m_layout;
};
