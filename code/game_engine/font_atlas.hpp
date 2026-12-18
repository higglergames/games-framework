#pragma once

#include "binary_file.hpp"
#include "opengl_functions.hpp"
#include "texture.hpp"
#include "texture_sampler.hpp"
#include "ttf_file.hpp"
#include "core/vec2.hpp"

// A font's glyphs filled into one texture at one pixel size, ready to draw text with. Each texel is how much
// of that pixel the glyph covers, so text is drawn by using it as alpha.
//
// It holds the characters 32 to 255 (Latin-1: English and most Western European letters) and the font's
// missing glyph, which every other character gets.
//
// It can be kept in a cache file: a PNG of the texture, with where each glyph is stored as text inside it. Loading
// it skips reading the font and filling its glyphs, which takes far longer than the atlas itself.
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

        // Where the image's top left corner is in the texture, in pixels from its top left.
        int x { };
        int y { };

        // The image's corners in the texture, from 0 to 1.
        core::vec2 texture_minimum;
        core::vec2 texture_maximum;
    };

    // Fills the font's glyphs.
    FontAtlas(const OpenGLFunctions& opengl, const TtfFile& font, const settings& settings);

    // Loads the atlas from the cache file if it was made from the same font file at the same size. Otherwise reads
    // the font, fills its glyphs and saves the atlas to the cache file, making its folder if needed. A damaged
    // cache file, or one that can't be saved, is reported and the atlas made without it.
    FontAtlas(const OpenGLFunctions& opengl, const BinaryFile& font_file, const settings& settings, const std::filesystem::path& cache_path);

    // The image for the character, or the missing glyph's for characters the atlas doesn't hold.
    [[nodiscard]] const glyph_image& glyph_for(char32_t character) const;

    // How far the font's letters reach above the baseline, in pixels.
    [[nodiscard]] float ascent() const;

    // From one line's baseline to the next one's, in pixels.
    [[nodiscard]] float line_height() const;

    // Makes the texture and its sampler available to the shaders on this unit.
    void bind(graphics::opengl::GLuint unit) const;

    // Whether it came from a cache file rather than from filling the font's glyphs.
    [[nodiscard]] bool loaded_from_cache() const;

private:
    // Everything the atlas is made of, before the texture is made from it.
    struct contents
    {
        // Without their texture corners, which come from x and y once the texture's size is known.
        std::unordered_map<std::uint32_t, glyph_image> images;
        std::unordered_map<char32_t, std::uint32_t>    glyph_indices;

        // width x height bytes, row by row from the top.
        std::vector<std::byte> pixels;
        int                    width  { };
        int                    height { };

        float ascent      { };
        float line_height { };

        bool from_cache { };
    };

    FontAtlas(const OpenGLFunctions& opengl, contents contents);

    // Fills the glyph of each character the atlas holds, and the missing glyph, and packs them into the smallest
    // texture they fit in. Throws if they don't fit in the largest one.
    [[nodiscard]] static contents fill(const TtfFile& font, float pixel_size);

    // The cache file's contents if it was made from the font file at the size, or fills the glyphs and saves
    // them to it.
    [[nodiscard]] static contents load_or_fill(const BinaryFile& font_file, float pixel_size, const std::filesystem::path& cache_path);

    // The cache file's contents, or nothing if there is no file, or it was made from another font file, at another
    // size or by an older version of this class. Throws if the file is damaged.
    [[nodiscard]] static std::optional<contents> load(const std::filesystem::path& cache_path, std::string_view font_fingerprint, float pixel_size);

    static void save(const contents& contents, const std::filesystem::path& cache_path, std::string_view font_fingerprint, float pixel_size);

    // The images by the font's glyph index, so characters that share a glyph share an image.
    std::unordered_map<std::uint32_t, glyph_image> m_images;
    std::unordered_map<char32_t, std::uint32_t>    m_glyph_indices;

    float m_ascent      { };
    float m_line_height { };

    bool m_loaded_from_cache { };

    Texture        m_texture;
    TextureSampler m_sampler;
};
