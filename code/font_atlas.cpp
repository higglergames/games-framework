#include "font_atlas.hpp"

#include "glyph_rasterizer.hpp"

// The texture's width in pixels. Its height grows to fit the glyphs.
constexpr int ATLAS_WIDTH = 512;

// Empty pixels around each glyph, so smooth filtering never blends in the glyph next to it.
constexpr int PADDING = 1;

// The Latin-1 characters, without the control characters 127 to 159, which have no glyphs.
constexpr char32_t FIRST_CHARACTER         = 32;
constexpr char32_t LAST_CHARACTER          = 255;
constexpr char32_t FIRST_CONTROL_CHARACTER = 127;
constexpr char32_t LAST_CONTROL_CHARACTER  = 159;

// Text is drawn at the size the glyphs were filled at, so the texture needs no smaller copies.
constexpr bool ATLAS_MIPMAPS = false;

FontAtlas::FontAtlas(const OpenGLFunctions& opengl, const TtfFile& font, const settings& settings)
    : FontAtlas(opengl, font, settings, pack(font, settings.pixel_size))
{
}

FontAtlas::FontAtlas(const OpenGLFunctions& opengl, const TtfFile& font, const settings& settings, packed_glyphs packed)
    : m_images(std::move(packed.images))
    , m_glyph_indices(std::move(packed.glyph_indices))
    , m_ascent(font.ascent() * settings.pixel_size)
    , m_line_height(font.line_height() * settings.pixel_size)
    , m_texture(opengl, { .width = ATLAS_WIDTH, .height = packed.height, .format = TextureFormat::R8, .mipmaps = ATLAS_MIPMAPS }, packed.pixels)
    , m_sampler(opengl, { .filter = TextureFilter::Linear, .wrap = TextureWrap::ClampToEdge })
{
}

const FontAtlas::glyph_image& FontAtlas::glyph_for(const char32_t character) const
{
    const auto found = m_glyph_indices.find(character);

    // The missing glyph, 0, is always in the atlas.
    return m_images.at(found != m_glyph_indices.end() ? found->second : 0);
}

float FontAtlas::ascent() const
{
    return m_ascent;
}

float FontAtlas::line_height() const
{
    return m_line_height;
}

void FontAtlas::bind(const GLuint unit) const
{
    m_texture.bind(unit);
    m_sampler.bind(unit);
}

FontAtlas::packed_glyphs FontAtlas::pack(const TtfFile& font, const float pixel_size)
{
    if (pixel_size <= 0.0f)
    {
        throw std::runtime_error(std::format("A font can't be {} pixels", pixel_size));
    }

    packed_glyphs packed;

    // The glyphs to fill, each once, starting with the missing glyph.
    std::vector<std::uint32_t> glyph_indices { 0 };

    for (char32_t character = FIRST_CHARACTER; character <= LAST_CHARACTER; ++character)
    {
        if (character >= FIRST_CONTROL_CHARACTER && character <= LAST_CONTROL_CHARACTER)
        {
            continue;
        }

        const std::uint32_t glyph_index = font.glyph_index(character);

        packed.glyph_indices.emplace(character, glyph_index);

        if (std::ranges::find(glyph_indices, glyph_index) == glyph_indices.end())
        {
            glyph_indices.push_back(glyph_index);
        }
    }

    // Each glyph's image and coverage, before they are placed.
    struct filled_glyph
    {
        std::uint32_t          glyph_index { };
        glyph_image            image;
        std::vector<std::byte> pixels;
    };

    std::vector<filled_glyph> filled;

    for (const std::uint32_t glyph_index : glyph_indices)
    {
        const TtfFile::glyph& glyph = font.glyphs()[glyph_index];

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
        math::vec2 minimum = glyph.contours.front().front().start * pixel_size;
        math::vec2 maximum = minimum;

        for (const std::vector<TtfFile::curve>& contour : glyph.contours)
        {
            for (const TtfFile::curve& curve : contour)
            {
                for (const math::vec2& point : { curve.start, curve.control, curve.end })
                {
                    minimum = { std::min(minimum.x, point.x * pixel_size), std::min(minimum.y, point.y * pixel_size) };
                    maximum = { std::max(maximum.x, point.x * pixel_size), std::max(maximum.y, point.y * pixel_size) };
                }
            }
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

        // From the font's ems, with y going up from the baseline, to the image's pixels, with y going down from
        // its top.
        const auto to_image = [pixel_size, left, top](const math::vec2& point)
        {
            return math::vec2 { point.x * pixel_size - static_cast<float>(left), static_cast<float>(top) - point.y * pixel_size };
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

    // Placed in rows from the tallest down, which wastes little space above the shorter ones.
    std::vector<filled_glyph*> by_height;

    for (filled_glyph& glyph : filled)
    {
        by_height.push_back(&glyph);
    }

    std::ranges::stable_sort(by_height, std::ranges::greater { }, [](const filled_glyph* glyph) { return glyph->image.height; });

    struct placement
    {
        int x { };
        int y { };
    };

    std::unordered_map<std::uint32_t, placement> placements;

    int x          = 0;
    int y          = 0;
    int row_height = 0;

    for (const filled_glyph* glyph : by_height)
    {
        if (glyph->image.width > ATLAS_WIDTH)
        {
            throw std::runtime_error(std::format("Glyph {} is {} pixels wide, wider than the {} pixel atlas", glyph->glyph_index, glyph->image.width, ATLAS_WIDTH));
        }

        if (x + glyph->image.width > ATLAS_WIDTH)
        {
            x          = 0;
            y         += row_height;
            row_height = 0;
        }

        placements.emplace(glyph->glyph_index, placement { .x = x, .y = y });

        x         += glyph->image.width;
        row_height = std::max(row_height, glyph->image.height);
    }

    // A power of two tall, which some GPUs store more tightly.
    packed.height = static_cast<int>(std::bit_ceil(static_cast<unsigned int>(std::max(y + row_height, 1))));
    packed.pixels.resize(static_cast<std::size_t>(ATLAS_WIDTH) * static_cast<std::size_t>(packed.height));

    const float texture_width  = static_cast<float>(ATLAS_WIDTH);
    const float texture_height = static_cast<float>(packed.height);

    for (filled_glyph& glyph : filled)
    {
        const placement& place = placements.at(glyph.glyph_index);

        for (int row = 0; row < glyph.image.height; ++row)
        {
            const auto source      = glyph.pixels.begin() + static_cast<std::ptrdiff_t>(row) * glyph.image.width;
            const auto destination = packed.pixels.begin() + static_cast<std::ptrdiff_t>(place.y + row) * ATLAS_WIDTH + place.x;

            std::copy(source, source + glyph.image.width, destination);
        }

        glyph.image.texture_minimum = { static_cast<float>(place.x) / texture_width, static_cast<float>(place.y) / texture_height };
        glyph.image.texture_maximum = { static_cast<float>(place.x + glyph.image.width) / texture_width, static_cast<float>(place.y + glyph.image.height) / texture_height };

        packed.images.emplace(glyph.glyph_index, glyph.image);
    }

    return packed;
}
