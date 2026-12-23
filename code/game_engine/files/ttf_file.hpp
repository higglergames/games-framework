#pragma once

#include "binary_file.hpp"
#include "core/vec2.hpp"

// A TrueType font read from a .ttf file: the outline and spacing of each glyph, and which glyph each character
// uses. Throws with the file name if the file isn't a font it can read. A broken glyph, or a broken character map
// when there is another, is skipped with a warning instead: the glyph is drawn as nothing, so one bad entry doesn't
// lose the whole font.
//
// Sizes are in ems, the font's size: drawn 32 pixels high, a font has 32 pixels to the em. y goes up from the
// baseline, and x goes right from the pen's position.
//
// It reads the cmap (format 4 or 12, Unicode, or a symbol font's map), head, hhea, hmtx, loca, glyf and maxp
// tables, including glyphs made of other glyphs, such as letters with accents. A glyph's outline is read when it is
// asked for, so a font with tens of thousands of glyphs costs only the ones used, and a broken glyph is only warned
// about if it is used. Fonts with CFF outlines (most .otf files) and font collections (.ttc) aren't supported.
// Kerning and the hinting instructions are skipped for now.
class TtfFile
{
public:
    // A piece of a glyph's outline: a quadratic Bezier curve from start to end, pulled towards control. A
    // straight piece has its control point halfway between start and end.
    struct curve
    {
        core::vec2 start   { };
        core::vec2 control { };
        core::vec2 end     { };
    };

    struct glyph
    {
        // Closed loops of curves, each ending where it starts. Outer loops go clockwise and holes go
        // counter-clockwise, so the filled area is always on the right.
        std::vector<std::vector<curve>> contours;

        // How far to move the pen to the right after the glyph.
        float advance { };
    };

    explicit TtfFile(const BinaryFile& file);

    [[nodiscard]] const std::filesystem::path& path() const;

    // The glyph for the character, or the font's missing glyph (often an empty box) if it has none. Read from
    // the font each time, as read_glyph does.
    [[nodiscard]] glyph glyph_for(char32_t character) const;

    // Which glyph the character uses: 0, the missing glyph, for characters the font has no glyph for. Different
    // characters can share a glyph.
    [[nodiscard]] std::uint32_t glyph_index(char32_t character) const;

    // The glyph at index, in the font's order, read from the font each time, so keep it rather than ask again.
    // Glyph 0 is the missing glyph. Throws std::out_of_range for an index from glyph_count() on.
    [[nodiscard]] glyph read_glyph(std::uint32_t index) const;

    [[nodiscard]] std::size_t glyph_count() const;

    // How far the font's letters reach above the baseline. Positive.
    [[nodiscard]] float ascent() const;

    // How far the font's letters reach below the baseline. Negative.
    [[nodiscard]] float descent() const;

    // The extra space the font wants between one line's lowest point and the next line's highest.
    [[nodiscard]] float line_gap() const;

    // From one line's baseline to the next one's.
    [[nodiscard]] float line_height() const;

private:
    // For the warnings about broken glyphs.
    std::filesystem::path m_path;

    // The glyf table's bytes, where each glyph's outline starts in them, and one more for where the last one
    // ends.
    std::vector<std::byte>     m_glyph_table;
    std::vector<std::uint32_t> m_glyph_locations;

    std::vector<float>                          m_advances;
    std::unordered_map<char32_t, std::uint32_t> m_glyph_indices;

    float m_em_per_unit { };
    float m_ascent      { };
    float m_descent     { };
    float m_line_gap    { };

    // How many broken glyphs have been read, so only the first few are warned about. Reading a glyph doesn't
    // change the font, only how much it has said about it.
    mutable std::size_t m_broken_glyphs_shown { };
};
