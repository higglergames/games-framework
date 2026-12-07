#pragma once

#include "mathematics/vec2.hpp"
#include "opengl_functions.hpp"
#include "texture.hpp"
#include "texture_sampler.hpp"
#include "ttf_file.hpp"

// A font's glyphs filled into one texture at one pixel size, ready to draw text with. Each texel is how much
// of that pixel the glyph covers, so text is drawn by using it as alpha.
//
// It holds the characters 32 to 255 (Latin-1: English and most Western European letters) and the font's
// missing glyph, which every other character gets.
class FontAtlas
{
public:
    struct settings
    {
        // How many pixels the font's em is, roughly the height from the bottom of a g to the top of an h.
        float pixel_size { 20.0f };
    };

    // Where a glyph is in the texture, and where to draw it.
    struct glyph_image
    {
        // In pixels.
        int width  { };
        int height { };

        // From the pen, on the baseline, to the image's top left corner, in pixels with y going down.
        int left { };
        int top  { };

        // How far to move the pen to the right after the glyph, in pixels.
        float advance { };

        // The image's corners in the texture, from 0 to 1.
        math::vec2 texture_minimum;
        math::vec2 texture_maximum;
    };

    FontAtlas(const OpenGLFunctions& opengl, const TtfFile& font, const settings& settings);

    // The image for the character, or the missing glyph's for characters the atlas doesn't hold.
    [[nodiscard]] const glyph_image& glyph_for(char32_t character) const;

    // How far the font's letters reach above the baseline, in pixels.
    [[nodiscard]] float ascent() const;

    // From one line's baseline to the next one's, in pixels.
    [[nodiscard]] float line_height() const;

    // Makes the texture and its sampler available to the shaders on this unit.
    void bind(GLuint unit) const;

private:
    // The glyphs filled and placed, before the texture is made from them.
    struct packed_glyphs
    {
        std::unordered_map<std::uint32_t, glyph_image> images;
        std::unordered_map<char32_t, std::uint32_t>    glyph_indices;

        // ATLAS_WIDTH x height bytes, row by row from the top.
        std::vector<std::byte> pixels;
        int                    height { };
    };

    FontAtlas(const OpenGLFunctions& opengl, const TtfFile& font, const settings& settings, packed_glyphs packed);

    // Fills the glyph of each character the atlas holds, and the missing glyph, and places them side by side in
    // rows.
    [[nodiscard]] static packed_glyphs pack(const TtfFile& font, float pixel_size);

    // The images by the font's glyph index, so characters that share a glyph share an image.
    std::unordered_map<std::uint32_t, glyph_image> m_images;
    std::unordered_map<char32_t, std::uint32_t>    m_glyph_indices;

    float m_ascent      { };
    float m_line_height { };

    Texture        m_texture;
    TextureSampler m_sampler;
};
