#pragma once

#include "binary_file.hpp"
#include "mathematics/vec2.hpp"

// A TrueType font read from a .ttf file: the outline and spacing of each glyph, and which glyph each character
// uses. Throws with the file name if the file isn't a font it can read. A broken glyph, or a broken character map
// when there is another, is skipped with a warning instead: the glyph is drawn as nothing, so one bad entry doesn't
// lose the whole font.
//
// Sizes are in ems, the font's size: drawn 32 pixels high, a font has 32 pixels to the em. y goes up from the
// baseline, and x goes right from the pen's position.
//
// It reads the cmap (format 4 or 12), head, hhea, hmtx, loca, glyf and maxp tables, including glyphs made of
// other glyphs, such as letters with accents. Fonts with CFF outlines (most .otf files) and font collections
// (.ttc) aren't supported. Kerning and the hinting instructions are skipped for now.
class TtfFile
{
public:
    // A piece of a glyph's outline: a quadratic Bezier curve from start to end, pulled towards control. A
    // straight piece has its control point halfway between start and end.
    struct curve
    {
        math::vec2 start;
        math::vec2 control;
        math::vec2 end;
    };

    struct glyph
    {
        // Closed loops of curves, each ending where it starts. Outer loops go clockwise and holes go
        // counter-clockwise, so the filled area is always on the right.
        std::vector<std::vector<curve>> contours;

        // How far to move the pen to the right after the glyph.
        float advance { };

        // The box around the outline. Zero for glyphs without one, such as the space.
        math::vec2 minimum;
        math::vec2 maximum;
    };

    explicit TtfFile(const BinaryFile& file);

    // The glyph for the character, or the font's missing glyph (often an empty box) if it has none.
    [[nodiscard]] const glyph& glyph_for(char32_t character) const;

    // Where glyph_for's glyph is in glyphs(): 0, the missing glyph, for characters the font has no glyph for.
    // Different characters can share a glyph.
    [[nodiscard]] std::uint32_t glyph_index(char32_t character) const;

    // Every glyph, in the font's order. The first one is the missing glyph.
    [[nodiscard]] const std::vector<glyph>& glyphs() const;

    // How far the font's letters reach above the baseline. Positive.
    [[nodiscard]] float ascent() const;

    // How far the font's letters reach below the baseline. Negative.
    [[nodiscard]] float descent() const;

    // The extra space the font wants between one line's lowest point and the next line's highest.
    [[nodiscard]] float line_gap() const;

    // From one line's baseline to the next one's.
    [[nodiscard]] float line_height() const;

private:
    std::vector<glyph>                          m_glyphs;
    std::unordered_map<char32_t, std::uint32_t> m_glyph_indices;

    float m_ascent   { };
    float m_descent  { };
    float m_line_gap { };
};
