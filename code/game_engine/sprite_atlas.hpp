#pragma once

#include "image.hpp"
#include "core/vec2.hpp"
#include "opengl/opengl_functions.hpp"
#include "opengl/texture.hpp"
#include "opengl/texture_sampler.hpp"

// Images packed side by side into one texture, so many sprites can be drawn with one texture in few draw calls.
//
// It is made from a folder of PNG files. Each one, in subfolders too, becomes a sprite named by its path in the
// folder without .png, with forward slashes, such as "ui/heart". The atlas is kept as two cache files: a PNG of
// the texture, and a text file with the same name and .txt that says where each image is in it:
//
//     version 2
//     sources 9ad0c4b3e5f16a72
//     files 51e07f2c9b8d43a0
//     picture c27d90be4413f58e
//     size 256 128
//     sprite 1 1 32 32 ui/heart
//
// with each sprite's x, y, width and height in pixels from the atlas's top left corner, then its name. Later
// starts load them instead of packing again, unless an image was added, removed, renamed or changed. sources is
// made from the images' contents, and files from their names, sizes and modification times, which are known
// without opening them. While files matches, the images aren't read at all. When it doesn't, such as after a
// checkout gives the files new times, the images are read and compared by sources, and if they are the same
// the cache is used, and its text file is given the new files. picture is made from the PNG's pixels, and shows
// that the two cache files belong together.
class SpriteAtlas
{
public:
    struct settings
    {
        // linear blends neighbouring pixels, which keeps sprites smooth when they are turned or scaled. nearest
        // keeps hard pixels, for pixel art.
        graphics::opengl::texture_sampler_filter filter { graphics::opengl::texture_sampler_filter::linear };
    };

    // TODO move this into a separate file
    // An image in the atlas.
    struct sprite
    {
        std::string name;

        // Where it is in the atlas, in pixels from its top left corner.
        int x      { };
        int y      { };
        int width  { };
        int height { };

        // Its corners in the texture, from 0 to 1.
        core::vec2 texture_minimum { };
        core::vec2 texture_maximum { };
    };

    // Loads the atlas from its cache files if they were made from the images in the folder as they are now.
    // Otherwise packs the images and saves the cache files, making their folder if needed. Damaged cache files,
    // or ones that can't be saved, are reported and the atlas packed without them. Throws if the folder holds
    // no PNG files, or one can't be read.
    SpriteAtlas(const OpenGLFunctions& opengl, const std::filesystem::path& images_directory, const std::filesystem::path& cache_path, const settings& settings);
    ~SpriteAtlas();

    // It owns its texture, which can't be copied.
    SpriteAtlas(const SpriteAtlas&)            = delete;
    SpriteAtlas& operator=(const SpriteAtlas&) = delete;

    // The sprite with the name. Throws if there is none.
    [[nodiscard]] const sprite& find(std::string_view name) const;

    // Every sprite, by name.
    [[nodiscard]] std::span<const sprite> sprites() const;

    // The texture's size, in pixels.
    [[nodiscard]] int width() const;
    [[nodiscard]] int height() const;

    // Whether it came from the cache files rather than from packing the images.
    [[nodiscard]] bool loaded_from_cache() const;

    // Makes the texture and its sampler available to the shaders on this unit.
    void bind(graphics::opengl::GLuint unit) const;

private:
    // A PNG file in the folder, not read yet.
    struct source
    {
        std::string           name;
        std::filesystem::path path;
        std::uintmax_t        size     { };
        std::int64_t          modified { };
    };

    // What the cache files are compared by. sources is empty until it is needed, as making it reads every image.
    struct fingerprints
    {
        std::string files;
        std::string sources;
    };

    // Everything the atlas is made of, before the texture is made from it.
    struct contents
    {
        // By name, without their texture corners, which come from their rectangles once the size is known.
        std::vector<sprite> sprites;

        // Straight (not premultiplied) alpha, row by row from the top.
        Image image;

        bool from_cache { };
    };

    SpriteAtlas(const OpenGLFunctions& opengl, contents contents, const settings& settings);

    // Every PNG file in the folder and its subfolders, by name, without reading them.
    [[nodiscard]] static std::vector<source> find_sources(const std::filesystem::path& images_directory);

    // From the sources' names, sizes and modification times, and the padding, without reading them.
    [[nodiscard]] static std::string files_fingerprint(std::span<const source> sources);

    // From the sources' names and contents, and the padding, reading them one at a time.
    [[nodiscard]] static std::string sources_fingerprint(std::span<const source> sources);

    // From the atlas's pixels.
    [[nodiscard]] static std::string picture_fingerprint(const Image& image);

    // The cache files' contents if they were made from the sources, with the padding this class has now, or packs
    // the sources and saves them.
    [[nodiscard]] static contents load_or_pack(const std::filesystem::path& images_directory, const std::filesystem::path& cache_path);

    // The cache files' contents, or nothing if there are none, or they were made from other images or by an
    // older version of this class. Fills in fingerprints.sources if it has to compare by it. Throws if they are
    // damaged.
    [[nodiscard]] static std::optional<contents> load(const std::filesystem::path& cache_path, std::span<const source> sources, fingerprints& fingerprints);

    static void save(const contents& contents, const std::filesystem::path& cache_path, const fingerprints& fingerprints);

    // Writes the cache's text file alone, for the PNG that is already there.
    static void save_text(const contents& contents, const std::filesystem::path& cache_path, const fingerprints& fingerprints);

    // Places the images in the smallest power of two texture they fit in, largest first.
    [[nodiscard]] static contents pack(std::span<const source> sources);

    // The cache's text file, beside its PNG.
    [[nodiscard]] static std::filesystem::path text_path(const std::filesystem::path& cache_path);

    std::vector<sprite> m_sprites;

    int  m_width             { };
    int  m_height            { };
    bool m_loaded_from_cache { };

    Texture        m_texture;
    TextureSampler m_sampler;
};
