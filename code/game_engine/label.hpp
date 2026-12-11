#pragma once

#include "control.hpp"
#include "font_atlas.hpp"
#include "text_layout.hpp"
#include "core/rgb.hpp"

// Where text goes across its control when the control is wider than the text.
enum class TextAlignment
{
    Left,
    Centre,
    Right
};

// A control that shows text, on one line or more.
class Label : public Control
{
public:
    struct settings
    {
        std::string text;

        // In linear color, like the text renderer's.
        core::rgb color { 1.0f, 1.0f, 1.0f };

        TextAlignment alignment { TextAlignment::Left };

        // The smallest size it takes, in pixels, such as to keep a column of labels as wide as its widest text
        // will be, or a label as tall as the controls beside it. The text is centred down it.
        core::vec2 minimum_size { };
    };

    // The font must outlive the label.
    Label(const FontAtlas& font, const settings& settings);

    [[nodiscard]] core::vec2 preferred_size() const override;

    void draw_text(TextRenderer& renderer) const override;

    void set_text(std::string_view text);

private:
    settings   m_settings;
    TextLayout m_layout;
};
