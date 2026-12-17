#include "sprite_atlas.hpp"

#include "fingerprint.hpp"
#include "line_parser.hpp"
#include "png_file.hpp"
#include "rectangle_packer.hpp"
#include "text_file.hpp"

namespace
{
    // Each image's edge pixels are repeated this many times around it, so smooth filtering at its edge blends in
    // its own pixels rather than the next image's.
    constexpr int PADDING = 1;

    // The largest atlas, in pixels on a side, which every OpenGL 4.5 GPU supports even if only barely.
    constexpr int MAXIMUM_SIZE = 8192;

    // Sprites are drawn at their size or close to it, so the texture needs no smaller copies.
    constexpr bool ATLAS_MIPMAPS = false;

    // The version of the cache files this class makes. Raise it whenever the images are placed or changed
    // differently, or the text file changes, so older cache files are packed again rather than used.
    constexpr int CACHE_VERSION = 1;

    // What sprite files end in.
    constexpr std::string_view IMAGE_EXTENSION = ".png";

    constexpr std::size_t RED   = 0;
    constexpr std::size_t ALPHA = 3;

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
            else if (keyword == "size")
            {
                m_result.width  = parse_integer(take_word(line));
                m_result.height = parse_integer(take_word(line));
            }
            else if (keyword == "sprite")
            {
                SpriteAtlas::sprite sprite;

                sprite.x      = parse_integer(take_word(line));
                sprite.y      = parse_integer(take_word(line));
                sprite.width  = parse_integer(take_word(line));
                sprite.height = parse_integer(take_word(line));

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

        [[nodiscard]] int parse_integer(const std::string_view text) const
        {
            int value { };

            if (const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value); text.empty() || error != std::errc { } || end != text.data() + text.size())
            {
                fail(std::format("'{}' is not a valid whole number", text));
            }

            return value;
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

    for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator { images_directory })
    {
        if (!entry.is_regular_file() || entry.path().extension() != IMAGE_EXTENSION)
        {
            continue;
        }

        std::string name = std::filesystem::relative(entry.path(), images_directory).replace_extension().generic_string();

        // The text file's comments start with #, and its lines end at a line feed.
        if (name.contains('#') || name.contains('\n') || name.starts_with(' ') || name.ends_with(' '))
        {
            throw std::runtime_error(std::format("The sprite '{}' can't be in an atlas: its name has a # or a line feed, or starts or ends with a space", name));
        }

        sources.push_back({ .name = std::move(name), .file = BinaryFile { entry.path() } });
    }

    if (sources.empty())
    {
        throw std::runtime_error(std::format("'{}' has no {} files to make a sprite atlas from", images_directory.string(), IMAGE_EXTENSION));
    }

    std::ranges::sort(sources, std::ranges::less { }, &source::name);

    return sources;
}

SpriteAtlas::contents SpriteAtlas::load_or_pack(const std::filesystem::path& images_directory, const std::filesystem::path& cache_path)
{
    const std::vector<source> sources = find_sources(images_directory);

    // Changes whenever an image is added, removed, renamed or changed.
    Fingerprint fingerprint;

    for (const source& source : sources)
    {
        fingerprint.add(source.name);
        fingerprint.add(source.file.content());
    }

    const std::string sources_fingerprint = fingerprint.to_string();

    try
    {
        if (std::optional<contents> loaded = load(cache_path, sources_fingerprint))
        {
            return std::move(*loaded);
        }
    }
    catch (const std::runtime_error& error)
    {
        std::println("{}, so the sprite atlas will be packed again", error.what());
    }

    contents packed = pack(sources);

    try
    {
        save(packed, cache_path, sources_fingerprint);
    }
    catch (const std::runtime_error& error)
    {
        std::println("Failed to save the sprite atlas to '{}': {}", cache_path.string(), error.what());
    }

    return packed;
}

std::optional<SpriteAtlas::contents> SpriteAtlas::load(const std::filesystem::path& cache_path, const std::string_view sources_fingerprint)
{
    if (!std::filesystem::exists(cache_path) || !std::filesystem::exists(text_path(cache_path)))
    {
        return std::nullopt;
    }

    CacheReader::result cache = CacheReader { TextFile { text_path(cache_path) } }.take_result();

    if (cache.version != std::format("{}", CACHE_VERSION) || cache.sources_fingerprint != sources_fingerprint)
    {
        return std::nullopt;
    }

    const PngFile png { BinaryFile { cache_path } };

    const auto fail = [&cache_path](const std::string_view message)
    {
        throw std::runtime_error(std::format("The sprite atlas '{}' is damaged: {}", cache_path.string(), message));
    };

    if (png.image().width() != cache.width || png.image().height() != cache.height)
    {
        fail(std::format("its image is {} x {} pixels, but its text file says {} x {}", png.image().width(), png.image().height(), cache.width, cache.height));
    }

    for (const sprite& sprite : cache.sprites)
    {
        if (sprite.x < 0 || sprite.y < 0 || sprite.width <= 0 || sprite.height <= 0 || sprite.x + sprite.width > cache.width || sprite.y + sprite.height > cache.height)
        {
            fail(std::format("'{}' is outside the image", sprite.name));
        }
    }

    std::ranges::sort(cache.sprites, std::ranges::less { }, &sprite::name);

    if (const auto twice = std::ranges::adjacent_find(cache.sprites, std::ranges::equal_to { }, &sprite::name); twice != cache.sprites.end())
    {
        fail(std::format("'{}' is listed twice", twice->name));
    }

    return contents { .sprites = std::move(cache.sprites), .image = png.image(), .from_cache = true };
}

void SpriteAtlas::save(const contents& contents, const std::filesystem::path& cache_path, const std::string_view sources_fingerprint)
{
    if (cache_path.has_parent_path())
    {
        std::filesystem::create_directories(cache_path.parent_path());
    }

    PngFile::write(contents.image, cache_path, { });

    std::string text = std::format("# The sprites in {}: x, y, width and height in pixels from its top left corner, then the name.\n"
                                   "version {}\nsources {}\nsize {} {}\n",
                                   cache_path.filename().string(), CACHE_VERSION, sources_fingerprint, contents.image.width(), contents.image.height());

    for (const sprite& sprite : contents.sprites)
    {
        text += std::format("sprite {} {} {} {} {}\n", sprite.x, sprite.y, sprite.width, sprite.height, sprite.name);
    }

    std::ofstream file { text_path(cache_path), std::ios::binary };

    file << text;

    if (!file)
    {
        throw std::runtime_error(std::format("Failed to write '{}'", text_path(cache_path).string()));
    }
}

SpriteAtlas::contents SpriteAtlas::pack(const std::span<const source> sources)
{
    std::vector<Image> images;

    for (const source& source : sources)
    {
        images.push_back(PngFile { source.file }.image());
    }

    // Each image with its padding.
    const auto padded_width  = [&images](const std::size_t index) { return images[index].width() + 2 * PADDING; };
    const auto padded_height = [&images](const std::size_t index) { return images[index].height() + 2 * PADDING; };

    // Largest first, by their longer side, then their area.
    std::vector<std::size_t> order(images.size());

    std::iota(order.begin(), order.end(), std::size_t { 0 });

    std::ranges::stable_sort(order, std::ranges::greater { }, [&](const std::size_t index)
    {
        return std::pair { std::max(padded_width(index), padded_height(index)), padded_width(index) * padded_height(index) };
    });

    // The smallest power of two size that could hold them all, wider than tall when not square, then larger
    // until they fit.
    std::int64_t area    = 0;
    int          widest  = 0;
    int          tallest = 0;

    for (std::size_t index = 0; index < images.size(); ++index)
    {
        area   += std::int64_t { padded_width(index) } * padded_height(index);
        widest  = std::max(widest, padded_width(index));
        tallest = std::max(tallest, padded_height(index));
    }

    int width  = 1;
    int height = 1;

    const auto grow = [&width, &height]
    {
        if (width <= height)
        {
            width *= 2;
        }
        else
        {
            height *= 2;
        }
    };

    while (std::int64_t { width } * height < area || width < widest || height < tallest)
    {
        grow();
    }

    std::vector<RectanglePacker::rectangle> placements(images.size());

    while (true)
    {
        if (width > MAXIMUM_SIZE || height > MAXIMUM_SIZE)
        {
            throw std::runtime_error(std::format("The sprites don't fit in a {} x {} atlas", MAXIMUM_SIZE, MAXIMUM_SIZE));
        }

        RectanglePacker packer { width, height };

        const bool all_fit = std::ranges::all_of(order, [&](const std::size_t index)
        {
            const std::optional<RectanglePacker::rectangle> placed = packer.insert(padded_width(index), padded_height(index));

            if (placed)
            {
                placements[index] = *placed;
            }

            return placed.has_value();
        });

        if (all_fit)
        {
            break;
        }

        grow();
    }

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
