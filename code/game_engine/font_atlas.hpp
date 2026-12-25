#pragma once

#include "core/vec2.hpp"
#include "files/binary_file.hpp"
#include "files/ttf_file.hpp"
#include "opengl/opengl_functions.hpp"
#include "opengl/texture.hpp"
#include "opengl/texture_sampler.hpp"

// A font's glyphs filled into one texture at one pixel size, ready to draw text with. Each texel is how much
// of that pixel the glyph covers, so text is drawn by using it as alpha.
//
// It holds the characters 32 to 255 (Latin-1: English and most Western European letters), those it is told to hold
// besides them, such as the letters of the player's language, and the font's missing glyph, which every other character
// gets.
//
// It can be kept in a cache file: a PNG of the texture, with where each glyph is stored as text inside it. Loading
// it skips reading the font and filling its glyphs, which takes far longer than the atlas itself.
class FontAtlas
{
public:
    struct settings
    {
        // How many interface pixels (see Control) the font's em is, roughly the height from the bottom of a g to
        // the top of an h.
        float pixel_size { 20.0f };

        // The interface scale it is drawn at (see WindowInput::interface_scale). The glyphs are filled at pixel_size
        // times it, so each texel covers one of the window's pixels and the text stays sharp at any scale.
        float interface_scale { 1.0f };

        // The characters to hold besides 32 to 255, in any order, such as LanguageTexts::characters(). It doesn't matter
        // if some are among those already, or there twice. The font must have them all, or making the atlas throws.
        std::u32string characters { };
    };

    // Where a glyph is in the texture, and where to draw it, in the atlas's pixels: interface_scale() of them make
    // an interface pixel.
    struct glyph_image
    {
        int width  { };
        int height { };

        // From the pen, on the baseline, to the image's top left corner, with y going down.
        int left { };
        int top  { };

        // How far to move the pen to the right after the glyph.
        float advance { };

        // Where the image's top left corner is in the texture, in pixels from its top left.
        int x { };
        int y { };

        // The image's corners in the texture, from 0 to 1.
        core::vec2 texture_minimum { };
        core::vec2 texture_maximum { };
    };

    // Fills the font's glyphs.
    FontAtlas(const OpenGLFunctions& opengl, const TtfFile& font, const settings& settings);

    // Loads the atlas from the cache file if it was made from the same font file at the same size, with the same
    // characters. Otherwise reads
    // the font, fills its glyphs and saves the atlas to the cache file, making its folder if needed. A damaged
    // cache file, or one that can't be saved, is reported and the atlas made without it.
    FontAtlas(const OpenGLFunctions& opengl, const BinaryFile& font_file, const settings& settings, const std::filesystem::path& cache_path);
    ~FontAtlas();

    // It owns its texture, which can't be copied.
    FontAtlas(const FontAtlas&)            = delete;
    FontAtlas& operator=(const FontAtlas&) = delete;

    // The image for the character, or the missing glyph's for characters the atlas doesn't hold.
    [[nodiscard]] const glyph_image& glyph_for(char32_t character) const;

    // How far the font's letters reach above the baseline, in interface pixels.
    [[nodiscard]] float ascent() const;

    // From one line's baseline to the next one's, in interface pixels.
    [[nodiscard]] float line_height() const;

    // How many of the atlas's pixels make an interface pixel: the interface scale it was made for.
    [[nodiscard]] float interface_scale() const;

    // Different for every atlas made, so text laid out in one can tell when another took its place, such as one
    // made again for a new interface scale, and lay itself out again.
    [[nodiscard]] std::uint64_t serial() const;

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

    FontAtlas(const OpenGLFunctions& opengl, contents contents, float interface_scale);

    // Fills the glyph of each character the atlas holds, 32 to 255 and the others, and the missing glyph, and packs them
    // into the smallest texture they fit in. Throws if they don't fit in the largest one, or the font has no glyph for
    // one of the others.
    [[nodiscard]] static contents fill(const TtfFile& font, float pixel_size, std::u32string_view others);

    // The cache file's contents if it was made from the font file at the size, with the same other characters and the
    // settings this class and the rasterizer have now, or fills the glyphs and saves them to it.
    [[nodiscard]] static contents load_or_fill(const BinaryFile& font_file, float pixel_size, std::u32string_view others, const std::filesystem::path& cache_path);

    // The characters that aren't among 32 to 255, each once and in order.
    [[nodiscard]] static std::u32string others_in(std::u32string_view characters);

    // The cache file's contents, or nothing if there is no file, or it was made from another font file, at another
    // size or by an older version of this class. Throws if the file is damaged.
    [[nodiscard]] static std::optional<contents> load(const std::filesystem::path& cache_path, std::string_view font_fingerprint, float pixel_size);

    static void save(const contents& contents, const std::filesystem::path& cache_path, std::string_view font_fingerprint, float pixel_size);

    // The images by the font's glyph index, so characters that share a glyph share an image.
    std::unordered_map<std::uint32_t, glyph_image> m_images;
    std::unordered_map<char32_t, std::uint32_t>    m_glyph_indices;

    // In the atlas's pixels.
    float m_ascent      { };
    float m_line_height { };

    float         m_interface_scale { };
    std::uint64_t m_serial        { };

    bool m_loaded_from_cache { };

    Texture        m_texture;
    TextureSampler m_sampler; // TODO to be moved in a common place where can be used by all the font_atlases/font_renderers?
};
