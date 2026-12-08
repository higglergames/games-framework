#pragma once

#include "font_atlas.hpp"
#include "mathematics/vec2.hpp"

// A piece of text laid out in a font: where each glyph's quad goes and which part of the atlas it shows. It is
// worked out once, and again only when the text changes, so text that stays the same costs nothing to lay out
// each frame. TextRenderer draws it anywhere on the screen.
class TextLayout
{
public:
    // A glyph's quad, in pixels from the text's top left corner, on whole pixels.
    struct glyph_quad
    {
        math::vec2 minimum;
        math::vec2 maximum;

        // Its corners in the atlas, from 0 to 1.
        math::vec2 texture_minimum;
        math::vec2 texture_maximum;
    };

    // UTF-8 text, where \n starts a new line. The font must outlive the layout.
    explicit TextLayout(const FontAtlas& font, std::string_view text = { });

    // Lays the text out again if it differs from the current one.
    void set_text(std::string_view text);

    [[nodiscard]] const std::string& text() const;
    [[nodiscard]] const FontAtlas&   font() const;

    // How wide and tall the text is drawn: the width of its widest line, and its lines' height, in pixels.
    [[nodiscard]] const math::vec2& size() const;

    // The glyphs that show something: spaces and other empty glyphs only move the pen, so they have no quad.
    [[nodiscard]] std::span<const glyph_quad> quads() const;

private:
    void lay_out();

    const FontAtlas& m_font;

    std::string             m_text;
    math::vec2              m_size;
    std::vector<glyph_quad> m_quads;
};
