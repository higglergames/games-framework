#pragma once

#include "font_atlas.hpp"
#include "core/vec2.hpp"

// Where text goes across its control when the control is wider than the text, and where each line goes across
// the text when its lines are of different widths.
enum class text_alignment
{
    left,
    centre,
    right
};

// A piece of text laid out in a font: where each glyph's quad goes and which part of the atlas it shows. It is
// worked out once, and again only when the text changes, so text that stays the same costs nothing to lay out
// each frame. TextRenderer draws it anywhere on the screen.
class TextLayout
{
public:
    // A glyph's quad, in interface pixels from the text's top left corner, on whole pixels of the window at the
    // font's interface scale.
    struct glyph_quad
    {
        core::vec2 minimum { };
        core::vec2 maximum { };

        // Its corners in the atlas, from 0 to 1.
        core::vec2 texture_minimum { };
        core::vec2 texture_maximum { };
    };

    // UTF-8 text, where \n starts a new line, each line aligned across the widest one. \r is left out, so Windows
    // line endings work, and \t moves on to the next tab stop, every 4 spaces. The font must outlive the layout.
    TextLayout(const FontAtlas& font, std::string_view text, text_alignment alignment);

    // Lays the text out again if it differs from the current one.
    void set_text(std::string_view text);

    // Lays the text out again in another font, which must outlive the layout, or aligned another way.
    void set_font(const FontAtlas& font);
    void set_alignment(text_alignment alignment);

    [[nodiscard]] const std::string& text() const;
    [[nodiscard]] const FontAtlas&   font() const;

    // How wide and tall the text is drawn: the width of its widest line, and its lines' height, in interface
    // pixels.
    [[nodiscard]] const core::vec2& size() const;

    // The glyphs that show something: spaces and other empty glyphs only move the pen, so they have no quad.
    [[nodiscard]] std::span<const glyph_quad> quads() const;

private:
    // Lays the text out again if the font was made again since, such as for a new interface scale, as its glyphs
    // are then elsewhere in its texture and of another size.
    void follow_font() const;

    void lay_out() const;

    // Never null.
    const FontAtlas* m_font { };

    std::string m_text;

    text_alignment m_alignment;

    // Laid out when the text changes, or the font: so also from size() and quads(), which are const.
    mutable core::vec2              m_size { };
    mutable std::vector<glyph_quad> m_quads;
    mutable std::uint64_t           m_font_serial { };
};
