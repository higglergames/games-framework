#include "font_atlas.hpp"

#include "fingerprint.hpp"
#include "glyph_rasterizer.hpp"
#include "logger.hpp"
#include "rectangle_packer.hpp"
#include "utf8.hpp"
#include "files/line_parser.hpp"
#include "files/png_file.hpp"
#include "platforms/file_system.hpp"

namespace
{
    // The largest atlas, in pixels on a side. Every GPU with OpenGL 4.5 takes textures of at least twice this.
    constexpr int MAXIMUM_SIZE = 8192;

    // Empty pixels around each glyph, so smooth filtering never blends in the glyph next to it.
    constexpr int PADDING = 1;

    // The Latin-1 characters, without the control characters 127 to 159, which have no glyphs.
    constexpr char32_t FIRST_CHARACTER         = 32;
    constexpr char32_t LAST_CHARACTER          = 255;
    constexpr char32_t FIRST_CONTROL_CHARACTER = 127;
    constexpr char32_t LAST_CONTROL_CHARACTER  = 159;

    // The serial of the last atlas made.
    std::uint64_t last_serial = 0;

    // The keyword of the PNG text that holds where each glyph is in a cache file.
    constexpr std::string_view CACHE_KEYWORD = "Font atlas";

    // The version of the cache files this class makes. Raise it whenever the code fills or places the glyphs
    // differently, or the text changes, so older cache files are made again rather than used. The settings above
    // and the rasterizer's are part of the font's fingerprint, so changing them makes the cache again by itself.
    constexpr int CACHE_VERSION = 2;

    // Reads a cache file's text, one line at a time:
    //
    //     version 1
    //     font 9ad0c4b3e5f16a72
    //     pixel_size 20
    //     ascent 19.3
    //     line_height 24
    //     glyph <index> <x> <y> <width> <height> <left> <top> <advance>
    //     character <code> <glyph index>
    //
    // with a glyph line for each glyph and a character line for each character.
    class CacheReader : public LineParser
    {
    public:
        // The glyphs and characters, without the texture's pixels.
        struct result
        {
            std::string version;
            std::string font_fingerprint;
            float       pixel_size  { };
            float       ascent      { };
            float       line_height { };

            std::unordered_map<std::uint32_t, FontAtlas::glyph_image> images;
            std::unordered_map<char32_t, std::uint32_t>               glyph_indices;
        };

        CacheReader(std::filesystem::path path, const std::string_view text)
            : LineParser(std::move(path))
        {
            parse(text);
        }

        [[nodiscard]] result take_result()
        {
            return std::move(m_result);
        }

    private:
        void parse_line(std::string_view line) override
        {
            const std::string_view keyword = take_word(line);

            if (keyword.empty())
            {
                return;
            }

            // A file from another version may lay its lines out differently, so nothing after its version is read.
            if (m_other_version)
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
            else if (keyword == "font")
            {
                m_result.font_fingerprint = std::string { take_word(line) };
            }
            else if (keyword == "pixel_size")
            {
                m_result.pixel_size = parse_float(take_word(line));
            }
            else if (keyword == "ascent")
            {
                m_result.ascent = parse_float(take_word(line));
            }
            else if (keyword == "line_height")
            {
                m_result.line_height = parse_float(take_word(line));
            }
            else if (keyword == "glyph")
            {
                const auto glyph_index = parse_integer<std::uint32_t>(take_word(line));

                FontAtlas::glyph_image image;

                image.x       = parse_integer<int>(take_word(line));
                image.y       = parse_integer<int>(take_word(line));
                image.width   = parse_integer<int>(take_word(line));
                image.height  = parse_integer<int>(take_word(line));
                image.left    = parse_integer<int>(take_word(line));
                image.top     = parse_integer<int>(take_word(line));
                image.advance = parse_float(take_word(line));

                if (!m_result.images.emplace(glyph_index, image).second)
                {
                    fail(std::format("Glyph {} is listed twice", glyph_index));
                }
            }
            else if (keyword == "character")
            {
                const auto character   = static_cast<char32_t>(parse_integer<std::uint32_t>(take_word(line)));
                const auto glyph_index = parse_integer<std::uint32_t>(take_word(line));

                m_result.glyph_indices.emplace(character, glyph_index);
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

FontAtlas::FontAtlas(const OpenGLFunctions& opengl, const TtfFile& font, const settings& settings)
    : FontAtlas(opengl, fill(font, settings.pixel_size * settings.interface_scale, others_in(settings.characters)), settings.interface_scale)
{
}

FontAtlas::FontAtlas(const OpenGLFunctions& opengl, const BinaryFile& font_file, const settings& settings, const std::filesystem::path& cache_path)
    : FontAtlas(opengl, load_or_fill(font_file, settings.pixel_size * settings.interface_scale, others_in(settings.characters), cache_path), settings.interface_scale)
{
}

FontAtlas::FontAtlas(const OpenGLFunctions& opengl, contents contents, const float interface_scale)
    : m_images(std::move(contents.images))
    , m_glyph_indices(std::move(contents.glyph_indices))
    , m_ascent(contents.ascent)
    , m_line_height(contents.line_height)
    , m_interface_scale(interface_scale)
    , m_serial(++last_serial)
    , m_loaded_from_cache(contents.from_cache)
    , m_sampler(opengl, { .filter = graphics::opengl::texture_sampler_filter::linear, .wrap = graphics::opengl::texture_sampler_wrap::clamp_to_edge })
{
    if (!(interface_scale > 0.0f))
    {
        throw std::runtime_error(std::format("A font can't be drawn at an interface scale of {}", interface_scale));
    }

    m_texture.create();
    m_texture.allocate({ .width = contents.width, .height = contents.height, .format = graphics::opengl::texture_format::r8 });
    m_texture.update(contents.pixels);

    const float texture_width  = static_cast<float>(contents.width);
    const float texture_height = static_cast<float>(contents.height);

    for (glyph_image& image : m_images | std::views::values)
    {
        image.texture_minimum = { static_cast<float>(image.x) / texture_width, static_cast<float>(image.y) / texture_height };
        image.texture_maximum = { static_cast<float>(image.x + image.width) / texture_width, static_cast<float>(image.y + image.height) / texture_height };
    }
}

FontAtlas::~FontAtlas()
{
    m_texture.destroy();
}

const FontAtlas::glyph_image& FontAtlas::glyph_for(const char32_t character) const
{
    const auto found = m_glyph_indices.find(character);

    // The missing glyph, 0, is always in the atlas.
    return m_images.at(found != m_glyph_indices.end() ? found->second : 0);
}

float FontAtlas::ascent() const
{
    return m_ascent / m_interface_scale;
}

float FontAtlas::line_height() const
{
    return m_line_height / m_interface_scale;
}

float FontAtlas::interface_scale() const
{
    return m_interface_scale;
}

std::uint64_t FontAtlas::serial() const
{
    return m_serial;
}

void FontAtlas::bind(const graphics::opengl::GLuint unit) const
{
    m_texture.bind(unit);
    m_sampler.bind(unit);
}

bool FontAtlas::loaded_from_cache() const
{
    return m_loaded_from_cache;
}

FontAtlas::contents FontAtlas::load_or_fill(const BinaryFile& font_file, const float pixel_size, const std::u32string_view others, const std::filesystem::path& cache_path)
{
    // Changes whenever the font file does, or a setting the glyphs are filled or placed with. The largest size
    // only decides whether they fit, so it isn't part of it.
    Fingerprint fingerprint;

    fingerprint.add(font_file.content());
    fingerprint.add(PADDING);
    fingerprint.add(FIRST_CHARACTER);
    fingerprint.add(LAST_CHARACTER);
    fingerprint.add(FIRST_CONTROL_CHARACTER);
    fingerprint.add(LAST_CONTROL_CHARACTER);
    fingerprint.add(std::as_bytes(std::span { others }));

    GlyphRasterizer::add_settings(fingerprint);

    const std::string font_fingerprint = fingerprint.to_string();

    try
    {
        if (std::optional<contents> loaded = load(cache_path, font_fingerprint, pixel_size))
        {
            return std::move(*loaded);
        }
    }
    catch (const std::runtime_error& error)
    {
        Logger::info("{}, so the font atlas will be made again", error.what());
    }

    contents filled = fill(TtfFile { font_file }, pixel_size, others);

    try
    {
        save(filled, cache_path, font_fingerprint, pixel_size);
    }
    catch (const std::runtime_error& error)
    {
        Logger::info("Failed to save the font atlas to '{}': {}", Utf8::from_path(cache_path), error.what());
    }

    return filled;
}

std::optional<FontAtlas::contents> FontAtlas::load(const std::filesystem::path& cache_path, const std::string_view font_fingerprint, const float pixel_size)
{
    if (!platform::FileSystem::exists(cache_path))
    {
        return std::nullopt;
    }

    const PngFile png { BinaryFile { cache_path } };

    const std::optional<std::string_view> text = png.find_text(CACHE_KEYWORD);

    if (!text)
    {
        throw std::runtime_error(std::format("'{}' has no font atlas text", Utf8::from_path(cache_path)));
    }

    CacheReader::result cache = CacheReader { cache_path, *text }.take_result();

    if (cache.version != std::format("{}", CACHE_VERSION) || cache.font_fingerprint != font_fingerprint || cache.pixel_size != pixel_size)
    {
        return std::nullopt;
    }

    const Image& image = png.image();

    const auto fail = [&cache_path](const std::string_view message)
    {
        throw std::runtime_error(std::format("'{}' is damaged: {}", Utf8::from_path(cache_path), message));
    };

    if (!std::has_single_bit(static_cast<unsigned int>(image.width())) || !std::has_single_bit(static_cast<unsigned int>(image.height())) || image.width() > MAXIMUM_SIZE || image.height() > MAXIMUM_SIZE)
    {
        fail(std::format("it is {} x {} pixels", image.width(), image.height()));
    }

    if (!cache.images.contains(0))
    {
        fail("the missing glyph isn't in it");
    }

    for (const auto& [glyph_index, glyph] : cache.images)
    {
        // The sizes are compared with the room left after the corner, since a damaged file's numbers can be large
        // enough for the corner plus the size to overflow.
        if (glyph.x < 0 || glyph.y < 0 || glyph.width < 0 || glyph.height < 0 || glyph.width > image.width() - glyph.x || glyph.height > image.height() - glyph.y)
        {
            fail(std::format("glyph {} is outside the image", glyph_index));
        }
    }

    for (const auto& [character, glyph_index] : cache.glyph_indices)
    {
        if (!cache.images.contains(glyph_index))
        {
            fail(std::format("character {} has glyph {}, which isn't in it", static_cast<std::uint32_t>(character), glyph_index));
        }
    }

    contents loaded
    {
        .images        = std::move(cache.images),
        .glyph_indices = std::move(cache.glyph_indices),
        .width         = image.width(),
        .height        = image.height(),
        .ascent        = cache.ascent,
        .line_height   = cache.line_height,
        .from_cache    = true
    };

    // The coverage was saved as gray, so any of the color channels holds it.
    loaded.pixels.reserve(static_cast<std::size_t>(image.width()) * static_cast<std::size_t>(image.height()));

    for (std::size_t index = 0; index < image.pixels().size(); index += Image::BYTES_PER_PIXEL)
    {
        loaded.pixels.push_back(image.pixels()[index]);
    }

    return loaded;
}

void FontAtlas::save(const contents& contents, const std::filesystem::path& cache_path, const std::string_view font_fingerprint, const float pixel_size)
{
    // The coverage as opaque gray, so image viewers show white glyphs on black.
    std::vector<std::byte> pixels;

    pixels.reserve(contents.pixels.size() * Image::BYTES_PER_PIXEL);

    for (const std::byte coverage : contents.pixels)
    {
        pixels.insert(pixels.end(), { coverage, coverage, coverage, std::byte { 255 } });
    }

    std::string text = std::format("version {}\nfont {}\npixel_size {}\nascent {}\nline_height {}\n", CACHE_VERSION, font_fingerprint, pixel_size, contents.ascent, contents.line_height);

    // In glyph and character order, so the same atlas always gives the same file.
    std::vector<std::uint32_t> glyph_indices;

    for (const std::uint32_t glyph_index : contents.images | std::views::keys)
    {
        glyph_indices.push_back(glyph_index);
    }

    std::ranges::sort(glyph_indices);

    for (const std::uint32_t glyph_index : glyph_indices)
    {
        const glyph_image& glyph = contents.images.at(glyph_index);

        text += std::format("glyph {} {} {} {} {} {} {} {}\n", glyph_index, glyph.x, glyph.y, glyph.width, glyph.height, glyph.left, glyph.top, glyph.advance);
    }

    std::vector<std::pair<char32_t, std::uint32_t>> characters { contents.glyph_indices.begin(), contents.glyph_indices.end() };

    std::ranges::sort(characters);

    for (const auto& [character, glyph_index] : characters)
    {
        text += std::format("character {} {}\n", static_cast<std::uint32_t>(character), glyph_index);
    }

    platform::FileSystem::make_folder_of(cache_path);

    const std::array<PngFile::text, 1> texts { PngFile::text { .keyword = std::string { CACHE_KEYWORD }, .content = std::move(text) } };

    PngFile::write(Image { contents.width, contents.height, std::move(pixels) }, cache_path, texts);
}

std::u32string FontAtlas::others_in(const std::u32string_view characters)
{
    const auto is_other = [](const char32_t character)
    {
        return character < FIRST_CHARACTER || character > LAST_CHARACTER || (character >= FIRST_CONTROL_CHARACTER && character <= LAST_CONTROL_CHARACTER);
    };

    const std::set<char32_t> others { std::from_range, characters | std::views::filter(is_other) };

    return { others.begin(), others.end() };
}

FontAtlas::contents FontAtlas::fill(const TtfFile& font, const float pixel_size, const std::u32string_view others)
{
    if (pixel_size <= 0.0f)
    {
        throw std::runtime_error(std::format("A font can't be {} pixels", pixel_size));
    }

    contents packed
    {
        .ascent      = font.ascent() * pixel_size,
        .line_height = font.line_height() * pixel_size
    };

    // The glyphs to fill, each once, starting with the missing glyph.
    std::vector<std::uint32_t> glyph_indices { 0 };

    const auto add_character = [&](const char32_t character, const std::uint32_t glyph_index)
    {
        packed.glyph_indices.emplace(character, glyph_index);

        if (std::ranges::find(glyph_indices, glyph_index) == glyph_indices.end())
        {
            glyph_indices.push_back(glyph_index);
        }
    };

    for (char32_t character = FIRST_CHARACTER; character <= LAST_CHARACTER; ++character)
    {
        if (character < FIRST_CONTROL_CHARACTER || character > LAST_CONTROL_CHARACTER)
        {
            add_character(character, font.glyph_index(character));
        }
    }

    std::string missing;

    for (const char32_t character : others)
    {
        const std::uint32_t glyph_index = font.glyph_index(character);

        if (glyph_index == 0)
        {
            missing += std::format(" {} (U+{:04X})", Utf8::encode({ &character, 1 }), static_cast<std::uint32_t>(character));
        }

        add_character(character, glyph_index);
    }

    if (!missing.empty())
    {
        throw std::runtime_error(std::format("The font '{}' has no glyph for{}", Utf8::from_path(font.path()), missing));
    }

    // Each glyph's image and coverage, before they are placed.
    struct filled_glyph
    {
        std::uint32_t          glyph_index { };
        glyph_image            image;
        std::vector<std::byte> pixels;
    };

    std::vector<filled_glyph> filled;

    // The area of the images made so far, in pixels.
    std::int64_t filled_area = 0;

    const std::string too_large = std::format("The glyphs at {} pixels don't fit in a {} x {} atlas", pixel_size, MAXIMUM_SIZE, MAXIMUM_SIZE);

    for (const std::uint32_t glyph_index : glyph_indices)
    {
        const TtfFile::glyph glyph = font.read_glyph(glyph_index);

        filled_glyph& result = filled.emplace_back();

        result.glyph_index   = glyph_index;
        result.image.advance = glyph.advance * pixel_size;

        // Glyphs without an outline, such as the space, only move the pen.
        if (glyph.contours.empty())
        {
            continue;
        }

        // The box around every point of the outline, in pixels. A curve stays between its points, so this
        // holds the whole outline, even if the font's own bounds are off.
        core::vec2 minimum = glyph.contours.front().front().start * pixel_size;
        core::vec2 maximum = minimum;

        for (const std::vector<TtfFile::curve>& contour : glyph.contours)
        {
            for (const TtfFile::curve& curve : contour)
            {
                for (const core::vec2& point : { curve.start, curve.control, curve.end })
                {
                    minimum = { std::min(minimum.x, point.x * pixel_size), std::min(minimum.y, point.y * pixel_size) };
                    maximum = { std::max(maximum.x, point.x * pixel_size), std::max(maximum.y, point.y * pixel_size) };
                }
            }
        }

        // A broken or hostile font can ask for a glyph millions of pixels across, so one that reaches further from
        // the pen than the largest atlas is refused before its image is made, as are glyphs that together can no
        // longer fit in it. Not within also catches a coordinate that isn't a number.
        const auto within = [](const float value)
        {
            return std::abs(value) <= static_cast<float>(MAXIMUM_SIZE);
        };

        if (!within(minimum.x) || !within(minimum.y) || !within(maximum.x) || !within(maximum.y))
        {
            throw std::runtime_error(std::format("Glyph {} at {} pixels reaches further than a {} x {} atlas", glyph_index, pixel_size, MAXIMUM_SIZE, MAXIMUM_SIZE));
        }

        // Whole pixels, so the glyph lines up with the screen's pixels when the pen is on one.
        const int left   = static_cast<int>(std::floor(minimum.x)) - PADDING;
        const int right  = static_cast<int>(std::ceil(maximum.x)) + PADDING;
        const int top    = static_cast<int>(std::ceil(maximum.y)) + PADDING;
        const int bottom = static_cast<int>(std::floor(minimum.y)) - PADDING;

        result.image.width  = right - left;
        result.image.height = top - bottom;
        result.image.left   = left;
        result.image.top    = -top;

        filled_area += std::int64_t { result.image.width } * result.image.height;

        if (result.image.width > MAXIMUM_SIZE || result.image.height > MAXIMUM_SIZE || filled_area > std::int64_t { MAXIMUM_SIZE } * MAXIMUM_SIZE)
        {
            throw std::runtime_error(too_large);
        }

        // From the font's ems, with y going up from the baseline, to the image's pixels, with y going down from
        // its top.
        const auto to_image = [pixel_size, left, top](const core::vec2& point)
        {
            return core::vec2 { point.x * pixel_size - static_cast<float>(left), static_cast<float>(top) - point.y * pixel_size };
        };

        GlyphRasterizer rasterizer { result.image.width, result.image.height };

        for (const std::vector<TtfFile::curve>& contour : glyph.contours)
        {
            for (const TtfFile::curve& curve : contour)
            {
                rasterizer.add_curve(to_image(curve.start), to_image(curve.control), to_image(curve.end));
            }
        }

        result.pixels = rasterizer.coverage();
    }

    // Each image already has its padding of empty pixels, so they can be packed edge to edge.
    std::vector<core::rect> sizes;

    for (const filled_glyph& glyph : filled)
    {
        sizes.push_back({ .width = glyph.image.width, .height = glyph.image.height });
    }

    const std::optional<RectanglePacker::packing> packing = RectanglePacker::pack(sizes, MAXIMUM_SIZE);

    if (!packing)
    {
        throw std::runtime_error(too_large);
    }

    packed.width  = packing->width;
    packed.height = packing->height;
    packed.pixels.resize(static_cast<std::size_t>(packed.width) * static_cast<std::size_t>(packed.height));

    for (std::size_t index = 0; index < filled.size(); ++index)
    {
        filled_glyph&    glyph = filled[index];
        const core::rect place = packing->placements[index];

        for (int row = 0; row < glyph.image.height; ++row)
        {
            const auto source      = glyph.pixels.begin() + static_cast<std::ptrdiff_t>(row) * glyph.image.width;
            const auto destination = packed.pixels.begin() + static_cast<std::ptrdiff_t>(place.y + row) * packed.width + place.x;

            std::copy(source, source + glyph.image.width, destination);
        }

        glyph.image.x = place.x;
        glyph.image.y = place.y;

        packed.images.emplace(glyph.glyph_index, glyph.image);
    }

    return packed;
}
