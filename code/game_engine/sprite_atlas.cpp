#include "sprite_atlas.hpp"

#include "fingerprint.hpp"
#include "logger.hpp"
#include "rectangle_packer.hpp"
#include "utf8.hpp"
#include "files/binary_file.hpp"
#include "files/line_parser.hpp"
#include "files/png_file.hpp"
#include "files/text_file.hpp"
#include "platforms/file_replacer.hpp"
#include "platforms/file_system.hpp"
#include "platforms/windows_error.hpp"

namespace
{
    // Each image's edge pixels are repeated this many times around it, so smooth filtering at its edge blends in
    // its own pixels rather than the next image's.
    constexpr int PADDING = 1;

    // The largest atlas, in pixels on a side. Every GPU with OpenGL 4.5 takes textures of at least twice this.
    constexpr int MAXIMUM_SIZE = 8192;

    // Sprites are drawn at their size or close to it, so the texture needs no smaller copies.
    constexpr bool ATLAS_MIPMAPS = false;

    // The version of the cache files this class makes. Raise it whenever the code places or changes the images
    // differently, or the text file changes, so older cache files are packed again rather than used. The padding
    // is part of the images' fingerprint, so changing it packs them again by itself.
    constexpr int CACHE_VERSION = 2;

    // What sprite files end in, in small letters. Capitals count too, such as .PNG.
    constexpr std::string_view IMAGE_EXTENSION = ".png";

    constexpr std::size_t RED   = 0;
    constexpr std::size_t ALPHA = 3;

    // True if the file's name ends in IMAGE_EXTENSION, in small or capital letters, as Windows doesn't tell them
    // apart.
    [[nodiscard]] bool is_image_file(const std::filesystem::path& path)
    {
        const std::wstring extension = path.extension().wstring();

        return std::ranges::equal(extension, IMAGE_EXTENSION, [](const wchar_t letter, const char wanted)
        {
            return (letter >= L'A' && letter <= L'Z' ? letter - L'A' + L'a' : letter) == static_cast<wchar_t>(wanted);
        });
    }

    // The image's pixels as bytes that can be changed.
    [[nodiscard]] std::vector<std::uint8_t> to_bytes(const Image& image)
    {
        std::vector<std::uint8_t> bytes(image.pixels().size());

        std::ranges::transform(image.pixels(), bytes.begin(), [](const std::byte value) { return std::to_integer<std::uint8_t>(value); });

        return bytes;
    }

    // Gives each fully transparent pixel next to a visible one the average color of its visible neighbours.
    // Smooth filtering blends a visible pixel's color with its transparent neighbours' colors too, which are
    // often black, and would leave a dark fringe around the image.
    void bleed_colors(std::vector<std::uint8_t>& pixels, const int width, const int height)
    {
        const std::vector<std::uint8_t> original = pixels;

        const auto at = [width](const int x, const int y) { return (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)) * Image::BYTES_PER_PIXEL; };

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                if (original[at(x, y) + ALPHA] != 0)
                {
                    continue;
                }

                std::array<int, 3> sum { };
                int                visible { };

                for (int neighbour_y = std::max(y - 1, 0); neighbour_y <= std::min(y + 1, height - 1); ++neighbour_y)
                {
                    for (int neighbour_x = std::max(x - 1, 0); neighbour_x <= std::min(x + 1, width - 1); ++neighbour_x)
                    {
                        const std::size_t neighbour = at(neighbour_x, neighbour_y);

                        if (original[neighbour + ALPHA] == 0)
                        {
                            continue;
                        }

                        for (std::size_t channel = 0; channel < sum.size(); ++channel)
                        {
                            sum[channel] += original[neighbour + channel];
                        }

                        ++visible;
                    }
                }

                for (std::size_t channel = 0; visible > 0 && channel < sum.size(); ++channel)
                {
                    pixels[at(x, y) + channel] = static_cast<std::uint8_t>((sum[channel] + visible / 2) / visible);
                }
            }
        }
    }

    // Reads a cache's text file, as SpriteAtlas describes.
    class CacheReader : public LineParser
    {
    public:
        struct result
        {
            std::string version;
            std::string sources_fingerprint;
            std::string files_fingerprint;
            std::string picture_fingerprint;
            int         width  { };
            int         height { };

            std::vector<SpriteAtlas::sprite> sprites;
        };

        explicit CacheReader(const TextFile& file)
            : LineParser(file.path())
        {
            parse(file.content());
        }

        [[nodiscard]] result take_result()
        {
            return std::move(m_result);
        }

    private:
        void parse_line(std::string_view line) override
        {
            const std::string_view keyword = take_word(line);

            // A file from another version may lay its lines out differently, so nothing after its version is read.
            if (keyword.empty() || m_other_version)
            {
                return;
            }

            if (m_result.version.empty() && keyword != "version")
            {
                fail("The first line isn't the version");
            }

            if (keyword == "version")
            {
                m_result.version = std::string { take_word(line) };
                m_other_version  = m_result.version != std::format("{}", CACHE_VERSION);
            }
            else if (keyword == "sources")
            {
                m_result.sources_fingerprint = std::string { take_word(line) };
            }
            else if (keyword == "files")
            {
                m_result.files_fingerprint = std::string { take_word(line) };
            }
            else if (keyword == "picture")
            {
                m_result.picture_fingerprint = std::string { take_word(line) };
            }
            else if (keyword == "size")
            {
                m_result.width  = parse_integer<int>(take_word(line));
                m_result.height = parse_integer<int>(take_word(line));
            }
            else if (keyword == "sprite")
            {
                SpriteAtlas::sprite sprite;

                sprite.x      = parse_integer<int>(take_word(line));
                sprite.y      = parse_integer<int>(take_word(line));
                sprite.width  = parse_integer<int>(take_word(line));
                sprite.height = parse_integer<int>(take_word(line));

                // The name is the rest of the line, so it can have spaces.
                sprite.name = std::string { trim(line) };

                if (sprite.name.empty())
                {
                    fail("A sprite has no name");
                }

                m_result.sprites.push_back(std::move(sprite));
                return;
            }
            else
            {
                fail(std::format("Unknown keyword '{}'", keyword));
            }

            if (!trim(line).empty())
            {
                fail(std::format("'{}' is left over", trim(line)));
            }
        }

        result m_result;
        bool   m_other_version { };
    };
}

SpriteAtlas::SpriteAtlas(const OpenGLFunctions& opengl, const std::filesystem::path& images_directory, const std::filesystem::path& cache_path, const settings& settings)
    : SpriteAtlas(opengl, load_or_pack(images_directory, cache_path), settings)
{
}

SpriteAtlas::SpriteAtlas(const OpenGLFunctions& opengl, contents contents, const settings& settings)
    : m_sprites(std::move(contents.sprites))
    , m_width(contents.image.width())
    , m_height(contents.image.height())
    , m_loaded_from_cache(contents.from_cache)
    , m_texture(opengl, { .width = m_width, .height = m_height, .format = TextureFormat::Srgb8Alpha8, .mipmaps = ATLAS_MIPMAPS }, contents.image.pixels())
    , m_sampler(opengl, { .filter = settings.filter, .wrap = TextureWrap::ClampToEdge })
{
    // The rows are uploaded from the top, so the texture's v goes down the image like y does.
    const float texture_width  = static_cast<float>(m_width);
    const float texture_height = static_cast<float>(m_height);

    for (sprite& sprite : m_sprites)
    {
        sprite.texture_minimum = { static_cast<float>(sprite.x) / texture_width, static_cast<float>(sprite.y) / texture_height };
        sprite.texture_maximum = { static_cast<float>(sprite.x + sprite.width) / texture_width, static_cast<float>(sprite.y + sprite.height) / texture_height };
    }
}

const SpriteAtlas::sprite& SpriteAtlas::find(const std::string_view name) const
{
    const auto found = std::ranges::lower_bound(m_sprites, name, std::ranges::less { }, &sprite::name);

    if (found == m_sprites.end() || found->name != name)
    {
        throw std::runtime_error(std::format("The sprite atlas has no sprite '{}'", name));
    }

    return *found;
}

std::span<const SpriteAtlas::sprite> SpriteAtlas::sprites() const
{
    return m_sprites;
}

int SpriteAtlas::width() const
{
    return m_width;
}

int SpriteAtlas::height() const
{
    return m_height;
}

bool SpriteAtlas::loaded_from_cache() const
{
    return m_loaded_from_cache;
}

void SpriteAtlas::bind(const graphics::opengl::GLuint unit) const
{
    m_texture.bind(unit);
    m_sampler.bind(unit);
}

std::vector<SpriteAtlas::source> SpriteAtlas::find_sources(const std::filesystem::path& images_directory)
{
    std::vector<source> sources;

    try
    {
        for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator { images_directory })
        {
            if (!entry.is_regular_file() || !is_image_file(entry.path()))
            {
                continue;
            }

            // In UTF-8, as the framework keeps its strings, whatever the machine's code page.
            std::string name = Utf8::from_path(std::filesystem::relative(entry.path(), images_directory).replace_extension().generic_wstring());

            // The text file's comments start with #, and its lines end at a line feed.
            if (name.contains('#') || name.contains('\n') || name.starts_with(' ') || name.ends_with(' '))
            {
                throw std::runtime_error(std::format("The sprite '{}' can't be in an atlas: its name has a # or a line feed, or starts or ends with a space", name));
            }

            // The size and time come with the folder's listing, so the file isn't opened.
            sources.push_back({ .name = std::move(name), .path = entry.path(), .size = entry.file_size(), .modified = entry.last_write_time().time_since_epoch().count() });
        }
    }
    // Its own text is in the PC's code page, and so are its paths.
    catch (const std::filesystem::filesystem_error& error)
    {
        throw std::runtime_error(std::format("Couldn't list the images in '{}': {}", Utf8::from_path(images_directory), platform::WindowsError::message(error.code())));
    }

    if (sources.empty())
    {
        throw std::runtime_error(std::format("'{}' has no {} files to make a sprite atlas from", Utf8::from_path(images_directory), IMAGE_EXTENSION));
    }

    std::ranges::sort(sources, std::ranges::less { }, &source::name);

    return sources;
}

std::string SpriteAtlas::files_fingerprint(const std::span<const source> sources)
{
    Fingerprint fingerprint;

    for (const source& source : sources)
    {
        fingerprint.add(source.name);
        fingerprint.add(source.size);
        fingerprint.add(source.modified);
    }

    fingerprint.add(PADDING);

    return fingerprint.to_string();
}

std::string SpriteAtlas::sources_fingerprint(const std::span<const source> sources)
{
    // Changes whenever an image is added, removed, renamed or changed, or the padding around them does. The
    // largest size only decides whether they fit, and the mipmaps aren't in the cache, so neither is part of it.
    Fingerprint fingerprint;

    for (const source& source : sources)
    {
        fingerprint.add(source.name);
        fingerprint.add(BinaryFile { source.path }.content());
    }

    fingerprint.add(PADDING);

    return fingerprint.to_string();
}

std::string SpriteAtlas::picture_fingerprint(const Image& image)
{
    Fingerprint fingerprint;

    fingerprint.add(image.pixels());

    return fingerprint.to_string();
}

SpriteAtlas::contents SpriteAtlas::load_or_pack(const std::filesystem::path& images_directory, const std::filesystem::path& cache_path)
{
    const std::vector<source> sources = find_sources(images_directory);

    fingerprints fingerprints { .files = files_fingerprint(sources), .sources = { } };

    try
    {
        if (std::optional<contents> loaded = load(cache_path, sources, fingerprints))
        {
            return std::move(*loaded);
        }
    }
    catch (const std::runtime_error& error)
    {
        Logger::info("{}, so the sprite atlas will be packed again", error.what());
    }

    if (fingerprints.sources.empty())
    {
        fingerprints.sources = sources_fingerprint(sources);
    }

    contents packed = pack(sources);

    try
    {
        save(packed, cache_path, fingerprints);
    }
    catch (const std::runtime_error& error)
    {
        Logger::info("Failed to save the sprite atlas to '{}': {}", Utf8::from_path(cache_path), error.what());
    }

    return packed;
}

std::optional<SpriteAtlas::contents> SpriteAtlas::load(const std::filesystem::path& cache_path, const std::span<const source> sources, fingerprints& fingerprints)
{
    if (!platform::FileSystem::exists(cache_path) || !platform::FileSystem::exists(text_path(cache_path)))
    {
        return std::nullopt;
    }

    CacheReader::result cache = CacheReader { TextFile { text_path(cache_path) } }.take_result();

    if (cache.version != std::format("{}", CACHE_VERSION))
    {
        return std::nullopt;
    }

    // Only when the names, sizes or times differ are the images read, to see whether they really changed.
    const bool same_files = cache.files_fingerprint == fingerprints.files;

    if (!same_files)
    {
        fingerprints.sources = sources_fingerprint(sources);

        if (cache.sources_fingerprint != fingerprints.sources)
        {
            return std::nullopt;
        }
    }

    const PngFile png { BinaryFile { cache_path } };

    const auto fail = [&cache_path](const std::string_view message)
    {
        throw std::runtime_error(std::format("The sprite atlas '{}' is damaged: {}", Utf8::from_path(cache_path), message));
    };

    if (png.image().width() != cache.width || png.image().height() != cache.height)
    {
        fail(std::format("its image is {} x {} pixels, but its text file says {} x {}", png.image().width(), png.image().height(), cache.width, cache.height));
    }

    // The two files are replaced one after the other, so when one of the writes fails, or two copies of the app write
    // at once, the text file of one set of images can end up beside the picture of another.
    if (picture_fingerprint(png.image()) != cache.picture_fingerprint)
    {
        fail("its image isn't the one its text file was made for");
    }

    for (const sprite& sprite : cache.sprites)
    {
        // The sizes are compared with the room left after the corner, since a damaged file's numbers can be large
        // enough for the corner plus the size to overflow.
        if (sprite.x < 0 || sprite.y < 0 || sprite.width <= 0 || sprite.height <= 0 || sprite.width > cache.width - sprite.x || sprite.height > cache.height - sprite.y)
        {
            fail(std::format("'{}' is outside the image", sprite.name));
        }
    }

    std::ranges::sort(cache.sprites, std::ranges::less { }, &sprite::name);

    if (const auto twice = std::ranges::adjacent_find(cache.sprites, std::ranges::equal_to { }, &sprite::name); twice != cache.sprites.end())
    {
        fail(std::format("'{}' is listed twice", twice->name));
    }

    // The fingerprints say the images are the same, but not that the text file lists them all: one cut off
    // part-way, by a crash or a full disk, would pass every other check. Both lists are sorted by name.
    if (cache.sprites.size() != sources.size())
    {
        fail(std::format("it lists {} sprites, but the folder has {} images", cache.sprites.size(), sources.size()));
    }

    if (const auto [listed, found] = std::ranges::mismatch(cache.sprites, sources, std::ranges::equal_to { }, &sprite::name, &source::name); listed != cache.sprites.end())
    {
        fail(std::format("it lists '{}' where the folder has '{}'", listed->name, found->name));
    }

    contents loaded { .sprites = std::move(cache.sprites), .image = png.image(), .from_cache = true };

    // The images are the same, so the next start can know it from the files alone again.
    if (!same_files)
    {
        try
        {
            save_text(loaded, cache_path, fingerprints);
        }
        catch (const std::runtime_error& error)
        {
            Logger::info("Failed to update the sprite atlas's text file: {}", error.what());
        }
    }

    return loaded;
}

void SpriteAtlas::save(const contents& contents, const std::filesystem::path& cache_path, const fingerprints& fingerprints)
{
    platform::FileSystem::make_folder_of(cache_path);

    PngFile::write(contents.image, cache_path, { });

    save_text(contents, cache_path, fingerprints);
}

void SpriteAtlas::save_text(const contents& contents, const std::filesystem::path& cache_path, const fingerprints& fingerprints)
{
    std::string text = std::format("version {}\nsources {}\nfiles {}\npicture {}\nsize {} {}\n", CACHE_VERSION, fingerprints.sources, fingerprints.files, picture_fingerprint(contents.image), contents.image.width(), contents.image.height());

    for (const sprite& sprite : contents.sprites)
    {
        text += std::format("sprite {} {} {} {} {}\n", sprite.x, sprite.y, sprite.width, sprite.height, sprite.name);
    }

    // As the PNG is, so a crash or a full disk never leaves a text file that stops part-way.
    try
    {
        platform::FileReplacer { text_path(cache_path) }.replace(text);
    }
    catch (const std::runtime_error& error)
    {
        throw std::runtime_error(std::format("Failed to write '{}': {}", Utf8::from_path(text_path(cache_path)), error.what()));
    }
}

SpriteAtlas::contents SpriteAtlas::pack(const std::span<const source> sources)
{
    std::vector<Image> images;

    for (const source& source : sources)
    {
        images.push_back(PngFile { BinaryFile { source.path } }.image());
    }

    // Each image with its padding.
    const auto padded_width  = [&images](const std::size_t index) { return images[index].width() + 2 * PADDING; };
    const auto padded_height = [&images](const std::size_t index) { return images[index].height() + 2 * PADDING; };

    std::vector<core::rect> sizes;

    for (std::size_t index = 0; index < images.size(); ++index)
    {
        sizes.push_back({ .width = padded_width(index), .height = padded_height(index) });
    }

    const std::optional<RectanglePacker::packing> packing = RectanglePacker::pack(sizes, MAXIMUM_SIZE);

    if (!packing)
    {
        throw std::runtime_error(std::format("The sprites don't fit in a {} x {} atlas", MAXIMUM_SIZE, MAXIMUM_SIZE));
    }

    const auto& [width, height, placements] = *packing;

    std::vector<std::byte> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * Image::BYTES_PER_PIXEL);
    std::vector<sprite>    sprites;

    for (std::size_t index = 0; index < images.size(); ++index)
    {
        const Image& image = images[index];

        std::vector<std::uint8_t> source = to_bytes(image);

        bleed_colors(source, image.width(), image.height());

        // The image inside its padding, whose pixels repeat the nearest edge pixel.
        const int left = placements[index].x + PADDING;
        const int top  = placements[index].y + PADDING;

        for (int y = -PADDING; y < image.height() + PADDING; ++y)
        {
            for (int x = -PADDING; x < image.width() + PADDING; ++x)
            {
                const std::size_t from = (static_cast<std::size_t>(std::clamp(y, 0, image.height() - 1)) * static_cast<std::size_t>(image.width()) + static_cast<std::size_t>(std::clamp(x, 0, image.width() - 1))) * Image::BYTES_PER_PIXEL;
                const std::size_t to   = (static_cast<std::size_t>(top + y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(left + x)) * Image::BYTES_PER_PIXEL;

                for (std::size_t channel = RED; channel <= ALPHA; ++channel)
                {
                    pixels[to + channel] = static_cast<std::byte>(source[from + channel]);
                }
            }
        }

        sprites.push_back({ .name = sources[index].name, .x = left, .y = top, .width = image.width(), .height = image.height() });
    }

    return { .sprites = std::move(sprites), .image = Image { width, height, std::move(pixels) } };
}

std::filesystem::path SpriteAtlas::text_path(const std::filesystem::path& cache_path)
{
    std::filesystem::path path = cache_path;

    return path.replace_extension(".txt");
}
