#include "ttf_file.hpp"

#include "big_endian_reader.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"

namespace
{
    // A table's name as the number it is stored as: its 4 characters, the first one in the highest byte.
    [[nodiscard]] constexpr std::uint32_t tag(const char (&name)[5])
    {
        return static_cast<std::uint32_t>(name[0]) << 24 | static_cast<std::uint32_t>(name[1]) << 16 | static_cast<std::uint32_t>(name[2]) << 8 | static_cast<std::uint32_t>(name[3]);
    }

    // The first 4 bytes of the file, which say what kind of font it is.
    constexpr std::uint32_t TRUETYPE_VERSION   = 0x00010000;
    constexpr std::uint32_t APPLE_TRUETYPE_TAG = tag("true");
    constexpr std::uint32_t CFF_TAG            = tag("OTTO");
    constexpr std::uint32_t COLLECTION_TAG     = tag("ttcf");

    // The head table starts its fields after this number, to show it is a real head table.
    constexpr std::uint32_t HEAD_MAGIC_NUMBER = 0x5F0F3CF5;

    // The last Unicode character. Character maps of broken fonts can go further.
    constexpr std::uint32_t LAST_CHARACTER = 0x10FFFF;

    // The units per em the TrueType specification allows. Fewer would make a glyph's coordinates, which are kept
    // in 16 bits, stand for a huge outline.
    constexpr std::uint16_t MINIMUM_UNITS_PER_EM = 16;
    constexpr std::uint16_t MAXIMUM_UNITS_PER_EM = 16384;

    // Glyphs made of glyphs made of glyphs... deeper than this are taken as a loop in a broken font.
    constexpr int MAXIMUM_COMPONENT_DEPTH = 8;

    // The most points and parts one glyph's outline can be made of. A glyph made of glyphs reads each part again
    // wherever it is used, so a broken or hostile font that uses its parts many times at every level could
    // otherwise make an outline far too large, or take far too long to read. TrueType numbers a glyph's points
    // with 16 bits, so no real glyph has more. Real glyphs are made of few parts: of the 260 TrueType fonts in
    // Windows 11, none has a glyph of more than 27, counting every use, as Segoe UI Emoji's largest are. Each
    // glyph that reaches this limit reads this many parts before it is skipped, so it is kept low: a font made
    // to reach it in every glyph costs about 0.1 ms a glyph, rather than 2 with a limit of 65,535.
    constexpr std::uint32_t MAXIMUM_OUTLINE_POINTS     = 65535;
    constexpr std::uint32_t MAXIMUM_OUTLINE_COMPONENTS = 1024;

    // How many points and parts one glyph's outline has used so far, counting every use of a part.
    struct outline_usage
    {
        std::uint32_t points     { };
        std::uint32_t components { };
    };

    // A point of a glyph's outline as the glyf table stores it: on the outline, or a control point that pulls
    // the curves on either side of it.
    struct outline_point
    {
        core::vec2 position { };
        bool       on_curve { };
    };

    using outline = std::vector<std::vector<outline_point>>;

    // Reads a TrueType font's tables, except for the glyphs' outlines, which OutlineReader reads when they are
    // needed: the line metrics, each glyph's advance and where its outline is, and the character to glyph map.
    class TtfParser
    {
    public:
        explicit TtfParser(const std::span<const std::byte> data)
            : m_data(data)
            , m_file(data)
        {
            read_table_directory();
            read_head();
            read_glyph_count();
            read_line_metrics();
            read_advances();
            read_glyph_locations();
            read_character_map();
        }

        [[nodiscard]] std::vector<float> take_advances()
        {
            return std::move(m_advances);
        }

        // Where each glyph's outline starts in the glyf table, and one more for where the last one ends.
        [[nodiscard]] std::vector<std::uint32_t> take_glyph_locations()
        {
            return std::move(m_glyph_locations);
        }

        // The glyf table's bytes, which hold the glyphs' outlines, so they can be read after the file is gone.
        [[nodiscard]] std::vector<std::byte> copy_glyph_table() const
        {
            const std::span<const std::byte> bytes = table_bytes("glyf");

            return { bytes.begin(), bytes.end() };
        }

        [[nodiscard]] float em_per_unit() const
        {
            return m_em_per_unit;
        }

        // What was skipped as broken, such as a damaged character map, for a warning.
        [[nodiscard]] std::vector<std::string> take_skipped()
        {
            return std::move(m_skipped);
        }

        [[nodiscard]] std::unordered_map<char32_t, std::uint32_t> take_glyph_indices()
        {
            return std::move(m_glyph_indices);
        }

        [[nodiscard]] float ascent() const
        {
            return m_ascent;
        }

        [[nodiscard]] float descent() const
        {
            return m_descent;
        }

        [[nodiscard]] float line_gap() const
        {
            return m_line_gap;
        }

    private:
        // Where a table is in the file, from the table directory.
        struct table_place
        {
            std::uint32_t offset { };
            std::uint32_t length { };
        };

        // Where each table is in the file.
        void read_table_directory()
        {
            const std::uint32_t version = m_file.read_uint32();

            if (version == CFF_TAG)
            {
                throw std::runtime_error("It has CFF outlines (an OpenType .otf font), which aren't supported");
            }

            if (version == COLLECTION_TAG)
            {
                throw std::runtime_error("It is a font collection (.ttc), which isn't supported");
            }

            if (version != TRUETYPE_VERSION && version != APPLE_TRUETYPE_TAG)
            {
                throw std::runtime_error("It isn't a TrueType font");
            }

            const std::uint16_t table_count = m_file.read_uint16();

            // The search range, entry selector and range shift, which help binary searches.
            m_file.skip(6);

            for (std::uint16_t table = 0; table < table_count; ++table)
            {
                const std::uint32_t name = m_file.read_uint32();

                // The checksum, which isn't checked.
                m_file.skip(4);

                const std::uint32_t offset = m_file.read_uint32();
                const std::uint32_t length = m_file.read_uint32();

                // Only where it is: it is checked against the file's size once it is read, so a damaged table
                // that isn't needed, such as a cut-off signature, doesn't stop the font from loading.
                m_tables.emplace(name, table_place { .offset = offset, .length = length });
            }
        }

        // The table with this name. Throws if the font doesn't have it, or it reaches past the end of the file.
        [[nodiscard]] BigEndianReader table(const char (&name)[5]) const
        {
            return BigEndianReader { table_bytes(name) };
        }

        [[nodiscard]] std::span<const std::byte> table_bytes(const char (&name)[5]) const
        {
            const auto found = m_tables.find(tag(name));

            if (found == m_tables.end())
            {
                throw std::runtime_error(std::format("It has no {} table", name));
            }

            const auto [offset, length] = found->second;

            if (offset > m_file.size() || length > m_file.size() - offset)
            {
                throw std::runtime_error(std::format("Its {} table, bytes {} to {}, reaches past the end of the file's {} bytes", name, offset, std::uint64_t { offset } + length, m_file.size()));
            }

            return m_data.subspan(offset, length);
        }

        void read_head()
        {
            BigEndianReader head = table("head");

            // The version and the font's revision.
            head.skip(8);

            // The checksum adjustment, which isn't checked.
            head.skip(4);

            if (head.read_uint32() != HEAD_MAGIC_NUMBER)
            {
                throw std::runtime_error("Its head table is damaged");
            }

            // The flags.
            head.skip(2);

            const std::uint16_t units_per_em = head.read_uint16();

            if (units_per_em < MINIMUM_UNITS_PER_EM || units_per_em > MAXIMUM_UNITS_PER_EM)
            {
                throw std::runtime_error(std::format("Its head table has {} units per em, outside {} to {}", units_per_em, MINIMUM_UNITS_PER_EM, MAXIMUM_UNITS_PER_EM));
            }

            m_em_per_unit = 1.0f / static_cast<float>(units_per_em);

            // The created and modified dates, the bounds of all glyphs, the style, the smallest readable size and
            // the font direction hint.
            head.skip(16 + 8 + 2 + 2 + 2);

            m_long_locations = head.read_int16() == 1;
        }

        void read_glyph_count()
        {
            BigEndianReader maxp = table("maxp");

            // The version.
            maxp.skip(4);

            m_glyph_count = maxp.read_uint16();

            if (m_glyph_count == 0)
            {
                throw std::runtime_error("It has no glyphs");
            }
        }

        void read_line_metrics()
        {
            BigEndianReader hhea = table("hhea");

            // The version.
            hhea.skip(4);

            m_ascent   = to_ems(hhea.read_int16());
            m_descent  = to_ems(hhea.read_int16());
            m_line_gap = to_ems(hhea.read_int16());

            // The widest advance, the smallest bearings, the largest extent, the caret slope and offset, 4
            // reserved fields and the metric data format.
            hhea.skip(2 + 2 + 2 + 2 + 2 + 2 + 2 + 8 + 2);

            m_advance_count = hhea.read_uint16();

            if (m_advance_count == 0 || m_advance_count > m_glyph_count)
            {
                throw std::runtime_error(std::format("Its hhea table has {} advances for {} glyphs", m_advance_count, m_glyph_count));
            }
        }

        // The hmtx table has an advance and a left side bearing for the first glyphs. The glyphs after them,
        // usually ones in a monospaced run, all use the last advance and only have a bearing.
        void read_advances()
        {
            BigEndianReader hmtx = table("hmtx");

            m_advances.resize(m_glyph_count);

            for (std::uint16_t index = 0; index < m_advance_count; ++index)
            {
                m_advances[index] = to_ems(hmtx.read_uint16());

                // The left side bearing, which the outline's own position already gives.
                hmtx.skip(2);
            }

            for (std::size_t index = m_advance_count; index < m_glyph_count; ++index)
            {
                m_advances[index] = m_advances[m_advance_count - 1];
            }
        }

        // Where each glyph's data starts in the glyf table. Glyph i goes up to where glyph i + 1 starts, so
        // there is one more location than there are glyphs.
        void read_glyph_locations()
        {
            BigEndianReader loca = table("loca");

            for (std::size_t index = 0; index <= m_glyph_count; ++index)
            {
                // Short locations are stored halved.
                m_glyph_locations.push_back(m_long_locations ? loca.read_uint32() : std::uint32_t { loca.read_uint16() } * 2);
            }
        }

        // Which glyph each character uses, from the cmap table's Unicode subtable.
        void read_character_map()
        {
            const BigEndianReader cmap = table("cmap");
            BigEndianReader       header = cmap;

            // The version.
            header.skip(2);

            const std::uint16_t subtable_count = header.read_uint16();

            // Format 12 covers every Unicode character, format 4 only the first 65536. Unicode subtables have
            // platform 0, or platform 3 (Windows) with encoding 1 (format 4) or 10 (format 12). A symbol font,
            // such as Wingdings, has only a Windows map with encoding 0 (symbol) in format 4, which is read when
            // there is no Unicode one.
            std::optional<std::uint32_t> format_12_offset;
            std::optional<std::uint32_t> format_4_offset;
            std::optional<std::uint32_t> symbol_offset;

            for (std::uint16_t subtable = 0; subtable < subtable_count; ++subtable)
            {
                const std::uint16_t platform = header.read_uint16();
                const std::uint16_t encoding = header.read_uint16();
                const std::uint32_t offset   = header.read_uint32();

                const bool symbol = platform == 3 && encoding == 0;

                if (platform != 0 && !(platform == 3 && (encoding == 1 || encoding == 10)) && !symbol)
                {
                    continue;
                }

                // A subtable outside the table is skipped, since another may do.
                std::uint16_t format { };

                try
                {
                    BigEndianReader format_reader = cmap;
                    format_reader.seek(offset);

                    format = format_reader.read_uint16();
                }
                catch (const std::runtime_error& error)
                {
                    m_skipped.push_back(std::format("character map {}: {}", subtable, error.what()));
                    continue;
                }

                if (symbol)
                {
                    if (format == 4 && !symbol_offset)
                    {
                        symbol_offset = offset;
                    }
                }
                else if (format == 12 && !format_12_offset)
                {
                    format_12_offset = offset;
                }
                else if (format == 4 && !format_4_offset)
                {
                    format_4_offset = offset;
                }
            }

            const bool symbol_font = !format_12_offset && !format_4_offset && symbol_offset;

            if (symbol_font)
            {
                format_4_offset = symbol_offset;
            }

            if (!format_12_offset && !format_4_offset)
            {
                throw std::runtime_error(m_skipped.empty()
                    ? std::string { "It has no Unicode or symbol character map in format 4 or 12" }
                    : std::format("It has no Unicode or symbol character map in format 4 or 12 it can read, the last skipped is {}", m_skipped.back()));
            }

            // Format 12 first, as it covers more. If it breaks part way, format 4 is tried instead. If every map
            // breaks, the characters read from the one that got furthest are kept, so a font with only a damaged
            // map still shows what it can.
            std::unordered_map<char32_t, std::uint32_t> best_partial;
            std::string                                 last_error;

            for (const auto& [offset, format] : { std::pair { format_12_offset, 12 }, std::pair { format_4_offset, 4 } })
            {
                if (!offset)
                {
                    continue;
                }

                m_glyph_indices.clear();

                try
                {
                    if (format == 12)
                    {
                        read_format_12(cmap, *offset);
                    }
                    else
                    {
                        read_format_4(cmap, *offset);
                    }

                    if (symbol_font)
                    {
                        add_symbol_characters();
                    }

                    return;
                }
                catch (const std::runtime_error& error)
                {
                    last_error = error.what();
                    m_skipped.push_back(std::format("the format {} character map: {}", format, last_error));

                    if (m_glyph_indices.size() > best_partial.size())
                    {
                        best_partial = std::move(m_glyph_indices);
                    }
                }
            }

            if (best_partial.empty())
            {
                throw std::runtime_error(std::format("It has no Unicode character map it can read: {}", last_error));
            }

            m_glyph_indices = std::move(best_partial);

            if (symbol_font)
            {
                add_symbol_characters();
            }
        }

        // A symbol font's map puts its glyphs at U+F020 to U+F0FF, characters Unicode keeps for private use.
        // Windows draws the characters 0x20 to 0xFF of text in such a font with them, so "J" in Wingdings is its
        // smiley, and they are given those glyphs here too, unless the map has them already.
        void add_symbol_characters()
        {
            constexpr char32_t FIRST_SYMBOL = 0xF020;
            constexpr char32_t LAST_SYMBOL  = 0xF0FF;
            constexpr char32_t SYMBOL_PAGE  = 0xF000;

            for (char32_t character = FIRST_SYMBOL; character <= LAST_SYMBOL; ++character)
            {
                if (const auto found = m_glyph_indices.find(character); found != m_glyph_indices.end())
                {
                    m_glyph_indices.try_emplace(character - SYMBOL_PAGE, found->second);
                }
            }
        }

        // Groups of characters that use glyphs in the same order. The groups must be in order and not overlap, as
        // the format asks, so no character is visited twice and reading them takes at most one step for each
        // character there is.
        void read_format_12(BigEndianReader cmap, const std::uint32_t offset)
        {
            cmap.seek(offset);

            // The format, a reserved field, the length and the language.
            cmap.skip(2 + 2 + 4 + 4);

            const std::uint32_t group_count = cmap.read_uint32();

            // Past the last character of the group before, so the first group may start at 0.
            std::uint32_t next_character = 0;

            for (std::uint32_t group = 0; group < group_count; ++group)
            {
                const std::uint32_t first_character = cmap.read_uint32();
                const std::uint32_t last_character  = cmap.read_uint32();
                const std::uint32_t first_glyph     = cmap.read_uint32();

                if (first_character > last_character || last_character > LAST_CHARACTER)
                {
                    throw std::runtime_error(std::format("Group {} runs from {:#x} to {:#x}, which isn't a range of characters", group, first_character, last_character));
                }

                if (first_character < next_character)
                {
                    throw std::runtime_error(std::format("Group {} starts at {:#x}, inside or before the group before it", group, first_character));
                }

                next_character = last_character + 1;

                // Only the characters whose glyphs exist, which can be none.
                if (first_glyph >= m_glyph_count)
                {
                    continue;
                }

                const std::uint32_t last_with_glyph = first_character + std::min(last_character - first_character, m_glyph_count - 1u - first_glyph);

                for (std::uint32_t character = first_character; character <= last_with_glyph; ++character)
                {
                    add_character(character, first_glyph + (character - first_character));
                }
            }
        }

        // Segments of characters, each with a step added to the character to find its glyph, or a place in an
        // array of glyphs. The segments must be in order and not overlap, as the format asks, so reading them
        // takes at most one step for each character there is.
        void read_format_4(BigEndianReader cmap, const std::uint32_t offset)
        {
            cmap.seek(offset);

            // The format, the length and the language.
            cmap.skip(2 + 2 + 2);

            const std::size_t segment_count = cmap.read_uint16() / 2;

            // The search range, entry selector and range shift, which help binary searches.
            cmap.skip(6);

            const std::size_t last_characters_at  = cmap.position();
            const std::size_t first_characters_at = last_characters_at + segment_count * 2 + 2;
            const std::size_t steps_at            = first_characters_at + segment_count * 2;
            const std::size_t range_offsets_at    = steps_at + segment_count * 2;

            const auto read_uint16_at = [&cmap](const std::size_t at)
            {
                cmap.seek(at);
                return cmap.read_uint16();
            };

            // Past the last character of the segment before, so the first segment may start at 0.
            std::uint32_t next_character = 0;

            for (std::size_t segment = 0; segment < segment_count; ++segment)
            {
                const std::uint32_t last_character  = read_uint16_at(last_characters_at  + segment * 2);
                const std::uint32_t first_character = read_uint16_at(first_characters_at + segment * 2);
                const std::uint16_t step            = read_uint16_at(steps_at            + segment * 2);
                const std::size_t   range_offset_at = range_offsets_at + segment * 2;
                const std::uint16_t range_offset    = read_uint16_at(range_offset_at);

                if (first_character > last_character)
                {
                    throw std::runtime_error(std::format("Segment {} runs from {:#x} down to {:#x}", segment, first_character, last_character));
                }

                if (first_character < next_character)
                {
                    throw std::runtime_error(std::format("Segment {} starts at {:#x}, inside or before the segment before it", segment, first_character));
                }

                next_character = last_character + 1;

                for (std::uint32_t character = first_character; character <= last_character; ++character)
                {
                    // The last segment ends with 0xFFFF, which isn't a character.
                    if (character == 0xFFFF)
                    {
                        break;
                    }

                    std::uint16_t glyph { };

                    if (range_offset == 0)
                    {
                        glyph = static_cast<std::uint16_t>(character + step);
                    }
                    else
                    {
                        // The offset counts in bytes from where it is stored itself.
                        glyph = read_uint16_at(range_offset_at + range_offset + (character - first_character) * 2);

                        if (glyph != 0)
                        {
                            glyph = static_cast<std::uint16_t>(glyph + step);
                        }
                    }

                    add_character(character, glyph);
                }
            }
        }

        // Glyph 0 is the missing glyph, which characters without a glyph get anyway, and broken fonts can name
        // glyphs that don't exist.
        void add_character(const std::uint32_t character, const std::uint32_t glyph)
        {
            if (glyph != 0 && glyph < m_glyph_count)
            {
                m_glyph_indices.emplace(static_cast<char32_t>(character), glyph);
            }
        }

        [[nodiscard]] float to_ems(const int units) const
        {
            return static_cast<float>(units) * m_em_per_unit;
        }

        std::span<const std::byte>                     m_data;
        BigEndianReader                                m_file;
        std::unordered_map<std::uint32_t, table_place> m_tables;

        float         m_em_per_unit    { };
        bool          m_long_locations { };
        std::uint16_t m_glyph_count    { };
        std::uint16_t m_advance_count  { };

        float m_ascent   { };
        float m_descent  { };
        float m_line_gap { };

        std::vector<float>                          m_advances;
        std::vector<std::uint32_t>                  m_glyph_locations;
        std::unordered_map<char32_t, std::uint32_t> m_glyph_indices;

        std::vector<std::string> m_skipped;
    };

    // Reads glyphs' outlines from a glyf table, one glyph at a time, as they are asked for.
    class OutlineReader
    {
    public:
        // locations are where each glyph starts in the table, and one more for where the last one ends.
        OutlineReader(const std::span<const std::byte> table, const std::span<const std::uint32_t> locations, const float em_per_unit)
            : m_table(table)
            , m_locations(locations)
            , m_em_per_unit(em_per_unit)
        {
        }

        // The glyph's outline as closed loops of curves, in ems. Throws if the glyph is broken.
        [[nodiscard]] std::vector<std::vector<TtfFile::curve>> contours(const std::uint32_t index) const
        {
            std::vector<std::vector<TtfFile::curve>> contours;
            outline_usage                            usage;

            for (const std::vector<outline_point>& contour : read_outline(index, 0, usage))
            {
                if (!contour.empty())
                {
                    contours.push_back(to_curves(contour));
                }
            }

            return contours;
        }

    private:
        // The glyph's bytes in the glyf table, or nothing for a glyph without an outline, such as the space.
        [[nodiscard]] std::optional<BigEndianReader> glyph_data(const std::uint32_t index) const
        {
            if (index + std::size_t { 1 } >= m_locations.size())
            {
                throw std::runtime_error(std::format("Glyph {} is out of range, there are {}", index, m_locations.size() - 1));
            }

            const std::uint32_t start = m_locations[index];
            const std::uint32_t end   = m_locations[index + 1];

            if (end < start)
            {
                throw std::runtime_error(std::format("Glyph {} ends before it starts", index));
            }

            if (end == start)
            {
                return std::nullopt;
            }

            return m_table.part(start, end - start);
        }

        // The glyph's contours in font units. depth counts how many glyphs this one is a part of, and usage what the
        // outline of the glyph being read has used so far.
        [[nodiscard]] outline read_outline(const std::uint32_t index, const int depth, outline_usage& usage) const
        {
            if (depth > MAXIMUM_COMPONENT_DEPTH)
            {
                throw std::runtime_error(std::format("Glyph {} is part of glyphs more than {} deep, which looks like a loop", index, MAXIMUM_COMPONENT_DEPTH));
            }

            std::optional<BigEndianReader> data = glyph_data(index);

            if (!data)
            {
                return { };
            }

            const std::int16_t contour_count = data->read_int16();

            // The glyph's bounds. FontAtlas works out its own box from the outline's points, which also holds
            // when a font's bounds are off.
            data->skip(8);

            // A negative count marks a glyph made of other glyphs.
            return contour_count >= 0 ? read_simple_outline(*data, contour_count, index, usage) : read_composite_outline(*data, depth, usage);
        }

        [[nodiscard]] static outline read_simple_outline(BigEndianReader& data, const std::int16_t contour_count, const std::uint32_t index, outline_usage& usage)
        {
            constexpr std::uint8_t ON_CURVE = 0x01;

            // The coordinate is a byte, with the sign in the SAME_OR_POSITIVE bit.
            constexpr std::uint8_t X_SHORT = 0x02;
            constexpr std::uint8_t Y_SHORT = 0x04;

            // The flags byte is followed by how many times more it is used.
            constexpr std::uint8_t REPEAT = 0x08;

            // For a short coordinate the byte is positive, otherwise the coordinate is the same as the last one.
            constexpr std::uint8_t X_SAME_OR_POSITIVE = 0x10;
            constexpr std::uint8_t Y_SAME_OR_POSITIVE = 0x20;

            std::vector<std::uint16_t> contour_ends;

            for (std::int16_t contour = 0; contour < contour_count; ++contour)
            {
                const std::uint16_t end = data.read_uint16();

                if (!contour_ends.empty() && end <= contour_ends.back())
                {
                    throw std::runtime_error(std::format("Glyph {} has contours that don't go forward", index));
                }

                contour_ends.push_back(end);
            }

            if (contour_ends.empty())
            {
                return { };
            }

            const std::size_t point_count = std::size_t { contour_ends.back() } + 1;

            usage.points += static_cast<std::uint32_t>(point_count);

            if (usage.points > MAXIMUM_OUTLINE_POINTS)
            {
                throw std::runtime_error(std::format("It is made of more than {} points", MAXIMUM_OUTLINE_POINTS));
            }

            // The hinting instructions, which aren't used.
            data.skip(data.read_uint16());

            std::vector<std::uint8_t> flags;

            while (flags.size() < point_count)
            {
                const std::uint8_t point_flags = data.read_uint8();
                const std::size_t  repeats     = point_flags & REPEAT ? data.read_uint8() : 0;

                flags.insert(flags.end(), std::min(repeats + 1, point_count - flags.size()), point_flags);
            }

            // Each coordinate is stored as how far it is from the previous point's.
            const auto read_coordinates = [&data, &flags](const std::uint8_t is_short, const std::uint8_t same_or_positive)
            {
                std::vector<float> coordinates;
                int                value { };

                for (const std::uint8_t point_flags : flags)
                {
                    if (point_flags & is_short)
                    {
                        const int step = data.read_uint8();

                        value += point_flags & same_or_positive ? step : -step;
                    }
                    else if (!(point_flags & same_or_positive))
                    {
                        value += data.read_int16();
                    }

                    coordinates.push_back(static_cast<float>(value));
                }

                return coordinates;
            };

            const std::vector<float> xs = read_coordinates(X_SHORT, X_SAME_OR_POSITIVE);
            const std::vector<float> ys = read_coordinates(Y_SHORT, Y_SAME_OR_POSITIVE);

            outline     contours;
            std::size_t point = 0;

            for (const std::uint16_t end : contour_ends)
            {
                std::vector<outline_point>& contour = contours.emplace_back();

                for (; point <= end; ++point)
                {
                    contour.push_back({ .position = { xs[point], ys[point] }, .on_curve = (flags[point] & ON_CURVE) != 0 });
                }
            }

            return contours;
        }

        [[nodiscard]] outline read_composite_outline(BigEndianReader& data, const int depth, outline_usage& usage) const
        {
            // The two arguments are 16 bits instead of 8.
            constexpr std::uint16_t ARGUMENTS_ARE_WORDS = 0x0001;

            // The arguments are an offset. Otherwise they are points to line up, which isn't supported.
            constexpr std::uint16_t ARGUMENTS_ARE_OFFSET = 0x0002;

            constexpr std::uint16_t HAS_SCALE          = 0x0008;
            constexpr std::uint16_t MORE_COMPONENTS    = 0x0020;
            constexpr std::uint16_t HAS_X_AND_Y_SCALE  = 0x0040;
            constexpr std::uint16_t HAS_TWO_BY_TWO     = 0x0080;
            constexpr std::uint16_t SCALED_OFFSET      = 0x0800;

            outline       contours;
            std::uint16_t flags { };

            do
            {
                flags = data.read_uint16();

                const std::uint16_t component = data.read_uint16();

                if (++usage.components > MAXIMUM_OUTLINE_COMPONENTS)
                {
                    throw std::runtime_error(std::format("It is made of more than {} parts", MAXIMUM_OUTLINE_COMPONENTS));
                }

                float first_argument  { };
                float second_argument { };

                if (flags & ARGUMENTS_ARE_WORDS)
                {
                    first_argument  = static_cast<float>(data.read_int16());
                    second_argument = static_cast<float>(data.read_int16());
                }
                else
                {
                    first_argument  = static_cast<float>(data.read_int8());
                    second_argument = static_cast<float>(data.read_int8());
                }

                // How the component's x and y axes are turned and stretched: x goes to (xx, xy) and y to
                // (yx, yy).
                float xx { 1.0f };
                float xy { 0.0f };
                float yx { 0.0f };
                float yy { 1.0f };

                if (flags & HAS_SCALE)
                {
                    xx = yy = data.read_f2dot14();
                }
                else if (flags & HAS_X_AND_Y_SCALE)
                {
                    xx = data.read_f2dot14();
                    yy = data.read_f2dot14();
                }
                else if (flags & HAS_TWO_BY_TWO)
                {
                    xx = data.read_f2dot14();
                    xy = data.read_f2dot14();
                    yx = data.read_f2dot14();
                    yy = data.read_f2dot14();
                }

                // Lining up points isn't supported, so such components stay where their own glyph puts them.
                core::vec2 offset { };

                if (flags & ARGUMENTS_ARE_OFFSET)
                {
                    offset = { first_argument, second_argument };

                    // Fonts from Apple scale the offset with the component, others mark it with this flag.
                    if (flags & SCALED_OFFSET)
                    {
                        offset = { xx * offset.x + yx * offset.y, xy * offset.x + yy * offset.y };
                    }
                }

                // A transform with a negative determinant mirrors the component, which turns its contours the other
                // way round. Their points are reversed to keep outer loops clockwise, or where a mirrored component
                // overlaps another one, the two would cancel out and leave a hole.
                const bool mirrored = xx * yy - xy * yx < 0.0f;

                for (std::vector<outline_point>& contour : read_outline(component, depth + 1, usage))
                {
                    for (outline_point& point : contour)
                    {
                        const core::vec2 original = point.position;

                        point.position = core::vec2 { xx * original.x + yx * original.y, xy * original.x + yy * original.y } + offset;
                    }

                    if (mirrored)
                    {
                        std::ranges::reverse(contour);
                    }

                    contours.push_back(std::move(contour));
                }
            }
            while (flags & MORE_COMPONENTS);

            return contours;
        }

        // Turns a contour's points, in font units, into curves in ems. Two control points in a row have an
        // implied point on the outline halfway between them, and a point on the outline after another one makes
        // a straight piece.
        [[nodiscard]] std::vector<TtfFile::curve> to_curves(const std::vector<outline_point>& contour) const
        {
            // The points with the implied ones added, so no two control points follow each other, even around
            // the end of the loop.
            std::vector<outline_point> points;

            for (std::size_t index = 0; index < contour.size(); ++index)
            {
                const outline_point& point = contour[index];
                const outline_point& next  = contour[(index + 1) % contour.size()];

                points.push_back({ .position = point.position * m_em_per_unit, .on_curve = point.on_curve });

                if (!point.on_curve && !next.on_curve)
                {
                    points.push_back({ .position = (point.position + next.position) * (0.5f * m_em_per_unit), .on_curve = true });
                }
            }

            // Start on a point on the outline. The contour is never empty, and with the implied points added there
            // is always one: even a single control point is followed by itself, so it gets an implied point too.
            std::ranges::rotate(points, std::ranges::find_if(points, [](const outline_point& point) { return point.on_curve; }));

            std::vector<TtfFile::curve> curves;
            core::vec2                  current = points.front().position;

            // Index points.size() is the first point again, closing the loop.
            for (std::size_t index = 1; index <= points.size(); )
            {
                const outline_point& point = points[index % points.size()];

                if (point.on_curve)
                {
                    curves.push_back({ .start = current, .control = (current + point.position) * 0.5f, .end = point.position });
                    current = point.position;
                    index  += 1;
                }
                else
                {
                    const core::vec2 end = points[(index + 1) % points.size()].position;

                    curves.push_back({ .start = current, .control = point.position, .end = end });
                    current = end;
                    index  += 2;
                }
            }

            return curves;
        }

        BigEndianReader                m_table;
        std::span<const std::uint32_t> m_locations;
        float                          m_em_per_unit { };
    };
}

TtfFile::TtfFile(const BinaryFile& file)
    : m_path(file.path())
{
    try
    {
        TtfParser parser { file.content() };

        m_glyph_table     = parser.copy_glyph_table();
        m_glyph_locations = parser.take_glyph_locations();
        m_advances        = parser.take_advances();
        m_glyph_indices   = parser.take_glyph_indices();
        m_em_per_unit     = parser.em_per_unit();
        m_ascent          = parser.ascent();
        m_descent         = parser.descent();
        m_line_gap        = parser.line_gap();

        // A few, so a badly broken font doesn't fill the console.
        constexpr std::size_t SHOWN_SKIPPED = 3;

        const auto skipped = parser.take_skipped();

        for (std::size_t index = 0; index < std::min(skipped.size(), SHOWN_SKIPPED); ++index)
        {
            core::Logger::error("{}: skipped {}", core::utf8::to_string(file.path()), skipped[index]);
        }

        if (skipped.size() > SHOWN_SKIPPED)
        {
            core::Logger::error("{}: skipped {} more broken parts", core::utf8::to_string(file.path()), skipped.size() - SHOWN_SKIPPED);
        }
    }
    catch (const std::runtime_error& error)
    {
        throw std::runtime_error(std::format("Failed to read font '{}': {}", core::utf8::to_string(file.path()), error.what()));
    }
}

const std::filesystem::path& TtfFile::path() const
{
    return m_path;
}

TtfFile::glyph TtfFile::glyph_for(const char32_t character) const
{
    return read_glyph(glyph_index(character));
}

TtfFile::glyph TtfFile::read_glyph(const std::uint32_t index) const
{
    if (index >= m_advances.size())
    {
        throw std::out_of_range(std::format("Glyph {} is out of range, the font '{}' has {}", index, core::utf8::to_string(m_path), m_advances.size()));
    }

    glyph read { .contours = { }, .advance = m_advances[index] };

    // A broken glyph is left without an outline, keeping its advance, so the rest of the font still works.
    try
    {
        read.contours = OutlineReader { m_glyph_table, m_glyph_locations, m_em_per_unit }.contours(index);
    }
    catch (const std::runtime_error& error)
    {
        // A few, so a badly broken font doesn't fill the console.
        constexpr std::size_t SHOWN_BROKEN_GLYPHS = 3;

        if (m_broken_glyphs_shown < SHOWN_BROKEN_GLYPHS)
        {
            core::Logger::error("{}: skipped glyph {}: {}", core::utf8::to_string(m_path), index, error.what());
        }
        else if (m_broken_glyphs_shown == SHOWN_BROKEN_GLYPHS)
        {
            core::Logger::error("{}: more broken glyphs are skipped without a warning", core::utf8::to_string(m_path));
        }

        ++m_broken_glyphs_shown;
    }

    return read;
}

std::size_t TtfFile::glyph_count() const
{
    return m_advances.size();
}

std::uint32_t TtfFile::glyph_index(const char32_t character) const
{
    const auto found = m_glyph_indices.find(character);

    return found != m_glyph_indices.end() ? found->second : 0;
}

float TtfFile::ascent() const
{
    return m_ascent;
}

float TtfFile::descent() const
{
    return m_descent;
}

float TtfFile::line_gap() const
{
    return m_line_gap;
}

float TtfFile::line_height() const
{
    return m_ascent - m_descent + m_line_gap;
}
