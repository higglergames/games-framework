#include "png_file.hpp"

#include "big_endian_reader.hpp"
#include "utf8.hpp"
#include "zlib.hpp"
#include "core/rgba8.hpp"
#include "platforms/file_replacer.hpp"

namespace
{
    // Every PNG file starts with these bytes.
    constexpr std::array<std::uint8_t, 8> SIGNATURE { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };

    // A chunk's type as the number it is stored as: its 4 characters, the first one in the highest byte.
    [[nodiscard]] constexpr std::uint32_t chunk_type(const char (&name)[5])
    {
        return static_cast<std::uint32_t>(name[0]) << 24 | static_cast<std::uint32_t>(name[1]) << 16 | static_cast<std::uint32_t>(name[2]) << 8 | static_cast<std::uint32_t>(name[3]);
    }

    constexpr auto HEADER       = chunk_type("IHDR");
    constexpr auto PALETTE      = chunk_type("PLTE");
    constexpr auto TRANSPARENCY = chunk_type("tRNS");
    constexpr auto IMAGE_DATA   = chunk_type("IDAT");
    constexpr auto END          = chunk_type("IEND");
    constexpr auto TEXT         = chunk_type("tEXt");
    constexpr auto ZIPPED_TEXT  = chunk_type("zTXt");

    // A text's keyword is 1 to 79 bytes, ended by a null byte.
    constexpr std::size_t MAXIMUM_KEYWORD_LENGTH = 79;

    // The only compression method zTXt chunks have: zlib.
    constexpr std::byte ZLIB_COMPRESSION { 0 };

    // The most a file's compressed texts may decompress to together, 16 MiB, far beyond a font atlas's glyph table.
    // One that goes past it is skipped, as a damaged one is.
    constexpr std::size_t MAXIMUM_TEXTS_SIZE = std::size_t { 16 } << 20;

    // A chunk whose type starts with a lowercase letter can be skipped. One with a capital is needed to show the
    // image right.
    constexpr std::uint32_t ANCILLARY_BIT = 0x20000000;

    // How the pixels are stored.
    enum class ColorType : std::uint8_t
    {
        Gray      = 0,
        Rgb       = 2,
        Palette   = 3,
        GrayAlpha = 4,
        Rgba      = 6
    };

    // What each row starts with: how its bytes were changed from the ones before and above them, to compress
    // better.
    enum class Filter : std::uint8_t
    {
        None    = 0,
        Sub     = 1,
        Up      = 2,
        Average = 3,
        Paeth   = 4
    };

    // Images larger than this many pixels are taken as damaged files rather than tried, since they would need
    // gigabytes of memory.
    constexpr std::uint64_t MAXIMUM_PIXELS = std::uint64_t { 1 } << 28;

    // Whether the keyword is one PNG allows: printable Latin-1 characters, with single spaces only between words.
    [[nodiscard]] bool is_valid_keyword(const std::string_view keyword)
    {
        if (keyword.empty() || keyword.size() > MAXIMUM_KEYWORD_LENGTH || keyword.front() == ' ' || keyword.back() == ' ' || keyword.contains("  "))
        {
            return false;
        }

        return std::ranges::all_of(keyword, [](const char letter)
        {
            const auto value = static_cast<unsigned char>(letter);

            return (value >= 32 && value <= 126) || value >= 161;
        });
    }

    // A pass of an interlaced image: the pixels from (x, y) every x_step across and y_step down.
    struct pass
    {
        std::uint32_t x      { };
        std::uint32_t y      { };
        std::uint32_t x_step { };
        std::uint32_t y_step { };
    };

    struct pass_size
    {
        std::uint32_t width     { };
        std::uint32_t height    { };
        std::size_t   row_bytes { };
    };

    // Adam7 interlacing sends a coarse image first and fills it in over 7 passes.
    constexpr std::array<pass, 7> ADAM7_PASSES
    {{
        { .x = 0, .y = 0, .x_step = 8, .y_step = 8 },
        { .x = 4, .y = 0, .x_step = 8, .y_step = 8 },
        { .x = 0, .y = 4, .x_step = 4, .y_step = 8 },
        { .x = 2, .y = 0, .x_step = 4, .y_step = 4 },
        { .x = 0, .y = 2, .x_step = 2, .y_step = 4 },
        { .x = 1, .y = 0, .x_step = 2, .y_step = 2 },
        { .x = 0, .y = 1, .x_step = 1, .y_step = 2 }
    }};

    constexpr pass WHOLE_IMAGE { .x = 0, .y = 0, .x_step = 1, .y_step = 1 };

    // The CRC-32 of each byte value, for the checksum every chunk ends with.
    constexpr std::array<std::uint32_t, 256> CRC_TABLE = []
    {
        std::array<std::uint32_t, 256> table { };

        for (std::uint32_t value = 0; value < table.size(); ++value)
        {
            std::uint32_t crc = value;

            for (int bit = 0; bit < 8; ++bit)
            {
                crc = crc & 1 ? 0xEDB88320 ^ crc >> 1 : crc >> 1;
            }

            table[value] = crc;
        }

        return table;
    }();

    [[nodiscard]] std::uint32_t crc32(const std::span<const std::byte> data)
    {
        std::uint32_t crc = 0xFFFFFFFF;

        for (const std::byte value : data)
        {
            crc = CRC_TABLE[(crc ^ std::to_integer<std::uint32_t>(value)) & 0xFF] ^ crc >> 8;
        }

        return crc ^ 0xFFFFFFFF;
    }

    // The predictor the Paeth filter uses: whichever of left, above and above left is closest to
    // left + above - above left.
    [[nodiscard]] std::uint8_t paeth(const std::uint8_t left, const std::uint8_t above, const std::uint8_t above_left)
    {
        const int estimate          = left + above - above_left;
        const int left_distance     = std::abs(estimate - left);
        const int above_distance    = std::abs(estimate - above);
        const int diagonal_distance = std::abs(estimate - above_left);

        if (left_distance <= above_distance && left_distance <= diagonal_distance)
        {
            return left;
        }

        return above_distance <= diagonal_distance ? above : above_left;
    }

    // What a filter predicts a byte to be, from the byte bytes_per_pixel to its left, the one above it, and the
    // one above that left one.
    [[nodiscard]] std::uint8_t prediction(const Filter filter, const std::uint8_t left, const std::uint8_t above, const std::uint8_t above_left)
    {
        switch (filter)
        {
            case Filter::Sub:     return left;
            case Filter::Up:      return above;
            case Filter::Average: return static_cast<std::uint8_t>((left + above) / 2);
            case Filter::Paeth:   return paeth(left, above, above_left);
            default:              return 0;
        }
    }

    // Reads a PNG file's chunks and turns its pixels into 8-bit RGBA.
    class PngReader
    {
    public:
        explicit PngReader(const std::span<const std::byte> data)
        {
            BigEndianReader reader { data };

            for (const std::uint8_t expected : SIGNATURE)
            {
                if (reader.read_uint8() != expected)
                {
                    throw std::runtime_error("It isn't a PNG file");
                }
            }

            read_chunks(reader, data);
            check_chunks();

            // Exactly this many bytes: any more and the image is damaged, so they aren't decompressed.
            const std::size_t size = pixel_data_size();

            const std::vector<std::byte> pixel_data = Zlib::decompress(m_compressed, size, size);

            // Checked before the pixels are made, which can take far more memory than the file, so a small file
            // that claims to hold a huge image takes none of it.
            if (pixel_data.size() < size)
            {
                throw std::runtime_error("Its pixel data ends early");
            }

            decode_pixels(pixel_data);
        }

        [[nodiscard]] Image take_image()
        {
            return { static_cast<int>(m_width), static_cast<int>(m_height), std::move(m_pixels) };
        }

        [[nodiscard]] std::vector<PngFile::text> take_texts()
        {
            return std::move(m_texts);
        }

    private:
        void read_chunks(BigEndianReader& reader, const std::span<const std::byte> data)
        {
            bool first = true;

            while (true)
            {
                const std::uint32_t length = reader.read_uint32();
                const std::size_t   start  = reader.position();
                const std::uint32_t type   = reader.read_uint32();

                BigEndianReader content = reader.part(reader.position(), length);
                reader.skip(length);

                // The checksum covers the type and the content.
                const bool damaged = reader.read_uint32() != crc32(data.subspan(start, length + std::size_t { 4 }));

                if (damaged && !(type & ANCILLARY_BIT))
                {
                    throw std::runtime_error(std::format("Its {} chunk is damaged", type_name(type)));
                }

                if (first && type != HEADER)
                {
                    throw std::runtime_error("Its first chunk isn't IHDR");
                }

                if (!first && type == HEADER)
                {
                    throw std::runtime_error("It has more than one IHDR chunk");
                }

                first = false;

                // Left out rather than failing the whole file, as the image can be shown without it.
                if (damaged)
                {
                    continue;
                }

                if (type == HEADER)
                {
                    read_header(content);
                }
                else if (type == PALETTE)
                {
                    read_palette(content, length);
                }
                else if (type == TRANSPARENCY)
                {
                    read_transparency(content, length);
                }
                else if (type == IMAGE_DATA)
                {
                    const std::span<const std::byte> bytes = data.subspan(start + 4, length);

                    m_compressed.insert(m_compressed.end(), bytes.begin(), bytes.end());
                }
                else if (type == TEXT || type == ZIPPED_TEXT)
                {
                    read_text(data.subspan(start + 4, length), type == ZIPPED_TEXT);
                }
                else if (type == END)
                {
                    return;
                }
                else if (!(type & ANCILLARY_BIT))
                {
                    throw std::runtime_error(std::format("It has a {} chunk, which is needed to show it but isn't supported", type_name(type)));
                }
            }
        }

        void read_header(BigEndianReader& content)
        {
            m_width     = content.read_uint32();
            m_height    = content.read_uint32();
            m_bit_depth = content.read_uint8();
            m_color     = static_cast<ColorType>(content.read_uint8());

            const std::uint8_t compression = content.read_uint8();
            const std::uint8_t filtering   = content.read_uint8();
            const std::uint8_t interlace   = content.read_uint8();

            if (m_width == 0 || m_height == 0 || std::uint64_t { m_width } * m_height > MAXIMUM_PIXELS)
            {
                throw std::runtime_error(std::format("It is {} x {} pixels", m_width, m_height));
            }

            if (compression != 0 || filtering != 0 || interlace > 1)
            {
                throw std::runtime_error("Its header has an unknown compression, filtering or interlace method");
            }

            m_interlaced = interlace == 1;

            // The bit depths each color type allows.
            const auto allows = [this](const std::initializer_list<std::uint8_t> depths)
            {
                return std::ranges::find(depths, m_bit_depth) != depths.end();
            };

            bool valid { };

            switch (m_color)
            {
                case ColorType::Gray:      valid = allows({ 1, 2, 4, 8, 16 }); m_channels = 1; break;
                case ColorType::Rgb:       valid = allows({ 8, 16 });          m_channels = 3; break;
                case ColorType::Palette:   valid = allows({ 1, 2, 4, 8 });     m_channels = 1; break;
                case ColorType::GrayAlpha: valid = allows({ 8, 16 });          m_channels = 2; break;
                case ColorType::Rgba:      valid = allows({ 8, 16 });          m_channels = 4; break;
                default:                   valid = false;                      break;
            }

            if (!valid)
            {
                throw std::runtime_error(std::format("It has color type {} with {} bits, which isn't a valid PNG", static_cast<int>(m_color), static_cast<int>(m_bit_depth)));
            }
        }

        void read_palette(BigEndianReader& content, const std::uint32_t length)
        {
            if (length % 3 != 0 || length == 0 || length > 256 * 3)
            {
                throw std::runtime_error(std::format("Its palette is {} bytes", length));
            }

            // Only one is allowed. A second would add its colours after the first's.
            if (!m_palette.empty())
            {
                throw std::runtime_error("It has two palettes");
            }

            for (std::uint32_t entry = 0; entry < length / 3; ++entry)
            {
                const std::uint8_t red   = content.read_uint8();
                const std::uint8_t green = content.read_uint8();
                const std::uint8_t blue  = content.read_uint8();

                m_palette.push_back({ red, green, blue, 255 });
            }
        }

        // For palette images, the alpha of the first palette entries. For gray and RGB images, the one color
        // that is fully transparent.
        // Transparency isn't needed to show the image, so a chunk too short for its color is left out rather than
        // failing the whole file, like a damaged text.
        void read_transparency(BigEndianReader& content, const std::uint32_t length)
        {
            // A gray level, or a red, green and blue, each 2 bytes.
            constexpr std::uint32_t GRAY_LENGTH = 2;
            constexpr std::uint32_t RGB_LENGTH  = 6;

            switch (m_color)
            {
                case ColorType::Palette:
                    for (std::uint32_t entry = 0; entry < length && entry < m_palette.size(); ++entry)
                    {
                        m_palette[entry].a = content.read_uint8();
                    }
                    break;

                case ColorType::Gray:
                    if (length >= GRAY_LENGTH)
                    {
                        m_transparent_color = std::array<std::uint16_t, 3> { content.read_uint16(), 0, 0 };
                    }
                    break;

                case ColorType::Rgb:
                    if (length >= RGB_LENGTH)
                    {
                        m_transparent_color = std::array<std::uint16_t, 3> { content.read_uint16(), content.read_uint16(), content.read_uint16() };
                    }
                    break;

                // Images with alpha have no use for it.
                default:
                    break;
            }
        }

        // Text isn't needed to show the image, so a damaged one is left out rather than failing the whole file.
        void read_text(const std::span<const std::byte> content, const bool compressed)
        {
            const auto separator = std::ranges::find(content, std::byte { 0 });

            if (separator == content.end())
            {
                return;
            }

            const auto keyword_length = static_cast<std::size_t>(separator - content.begin());

            PngFile::text text { .keyword = { reinterpret_cast<const char*>(content.data()), keyword_length } };

            if (!is_valid_keyword(text.keyword))
            {
                return;
            }

            std::span<const std::byte> rest = content.subspan(keyword_length + 1);

            if (compressed)
            {
                if (rest.empty() || rest.front() != ZLIB_COMPRESSION)
                {
                    return;
                }

                try
                {
                    const std::vector<std::byte> decompressed = Zlib::decompress(rest.subspan(1), 0, m_text_bytes_left);

                    m_text_bytes_left -= decompressed.size();

                    text.content.assign(reinterpret_cast<const char*>(decompressed.data()), decompressed.size());
                }
                catch (const std::runtime_error&)
                {
                    // It may have decompressed almost all that was left before it failed. Halved, any number of
                    // them take no more work than two texts of the full size, and one still leaves plenty.
                    m_text_bytes_left /= 2;
                    return;
                }
            }
            else
            {
                text.content.assign(reinterpret_cast<const char*>(rest.data()), rest.size());
            }

            m_texts.push_back(std::move(text));
        }

        // The header is always there: read_chunks requires it first, and read_header rejects a size of 0.
        void check_chunks() const
        {
            if (m_compressed.empty())
            {
                throw std::runtime_error("It has no IDAT chunk");
            }

            if (m_color == ColorType::Palette && m_palette.empty())
            {
                throw std::runtime_error("It is a palette image without a PLTE chunk");
            }
        }

        // The passes the pixels come in: all 7 for interlaced images, otherwise one of the whole image.
        [[nodiscard]] std::span<const pass> passes() const
        {
            return m_interlaced ? std::span<const pass> { ADAM7_PASSES } : std::span<const pass> { &WHOLE_IMAGE, 1 };
        }

        // How many pixels a pass has across and down, and how many bytes each of its rows takes.
        [[nodiscard]] pass_size size_of(const pass& current) const
        {
            // A small image has nothing in some passes.
            const std::uint32_t width  = m_width > current.x ? (m_width - current.x + current.x_step - 1) / current.x_step : 0;
            const std::uint32_t height = m_height > current.y ? (m_height - current.y + current.y_step - 1) / current.y_step : 0;

            const std::size_t bits_per_pixel = std::size_t { m_channels } * m_bit_depth;

            return { .width = width, .height = height, .row_bytes = (width * bits_per_pixel + 7) / 8 };
        }

        // How many bytes the pixel data decompresses to: each row of each pass, after the byte of its filter.
        [[nodiscard]] std::size_t pixel_data_size() const
        {
            std::size_t total = 0;

            for (const pass& current : passes())
            {
                const pass_size size = size_of(current);

                if (size.width > 0)
                {
                    total += size.height * (1 + size.row_bytes);
                }
            }

            return total;
        }

        // Undoes each row's filter and turns its samples into RGBA, one pass at a time for interlaced images.
        void decode_pixels(const std::vector<std::byte>& data)
        {
            m_pixels.resize(std::size_t { m_width } * m_height * Image::BYTES_PER_PIXEL);

            const std::size_t bits_per_pixel = std::size_t { m_channels } * m_bit_depth;

            // Filters work on whole bytes, comparing each byte with the one a pixel to the left, or one byte
            // back for pixels smaller than a byte.
            const std::size_t filter_distance = std::max<std::size_t>(bits_per_pixel / 8, 1);

            std::size_t offset = 0;

            for (const pass& current : passes())
            {
                const auto [pass_width, pass_height, row_bytes] = size_of(current);

                if (pass_width == 0 || pass_height == 0)
                {
                    continue;
                }

                std::vector<std::uint8_t> previous(row_bytes);
                std::vector<std::uint8_t> row(row_bytes);

                for (std::uint32_t row_index = 0; row_index < pass_height; ++row_index)
                {
                    if (offset + 1 + row_bytes > data.size())
                    {
                        throw std::runtime_error("Its pixel data ends early");
                    }

                    const auto filter = static_cast<Filter>(data[offset]);

                    if (std::to_underlying(filter) > std::to_underlying(Filter::Paeth))
                    {
                        throw std::runtime_error(std::format("A row has the unknown filter {}", static_cast<int>(filter)));
                    }

                    for (std::size_t index = 0; index < row_bytes; ++index)
                    {
                        const std::uint8_t left       = index >= filter_distance ? row[index - filter_distance] : 0;
                        const std::uint8_t above_left = index >= filter_distance ? previous[index - filter_distance] : 0;

                        row[index] = static_cast<std::uint8_t>(std::to_integer<std::uint8_t>(data[offset + 1 + index]) + prediction(filter, left, previous[index], above_left));
                    }

                    offset += 1 + row_bytes;

                    for (std::uint32_t column = 0; column < pass_width; ++column)
                    {
                        const std::size_t x = current.x + std::size_t { column } * current.x_step;
                        const std::size_t y = current.y + std::size_t { row_index } * current.y_step;

                        write_pixel(row, column, (y * m_width + x) * Image::BYTES_PER_PIXEL);
                    }

                    std::swap(previous, row);
                }
            }
        }

        // The sample at index in an unfiltered row, at the image's bit depth.
        [[nodiscard]] std::uint16_t sample(const std::vector<std::uint8_t>& row, const std::size_t index) const
        {
            if (m_bit_depth == 16)
            {
                return static_cast<std::uint16_t>(row[index * 2] << 8 | row[index * 2 + 1]);
            }

            if (m_bit_depth == 8)
            {
                return row[index];
            }

            // Samples smaller than a byte are packed from its highest bits down.
            const std::size_t bit   = index * m_bit_depth;
            const int         shift = 8 - m_bit_depth - static_cast<int>(bit % 8);

            return static_cast<std::uint16_t>(row[bit / 8] >> shift & ((1 << m_bit_depth) - 1));
        }

        // A sample at the image's bit depth stretched or rounded to 0 to 255.
        [[nodiscard]] std::uint8_t to_8_bits(const std::uint16_t value) const
        {
            if (m_bit_depth == 16)
            {
                return static_cast<std::uint8_t>((value + 128u) / 257u);
            }

            return static_cast<std::uint8_t>(value * 255u / ((1u << m_bit_depth) - 1));
        }

        // Turns the pixel at column of an unfiltered row into RGBA at offset in the image.
        void write_pixel(const std::vector<std::uint8_t>& row, const std::size_t column, const std::size_t offset)
        {
            const std::size_t first = column * m_channels;

            core::rgba8 pixel { };

            switch (m_color)
            {
                case ColorType::Gray:
                {
                    const std::uint16_t gray  = sample(row, first);
                    const std::uint8_t  level = to_8_bits(gray);

                    pixel = { level, level, level, m_transparent_color && (*m_transparent_color)[0] == gray ? std::uint8_t { 0 } : std::uint8_t { 255 } };
                    break;
                }

                case ColorType::Rgb:
                {
                    const std::array<std::uint16_t, 3> color { sample(row, first), sample(row, first + 1), sample(row, first + 2) };

                    pixel = { to_8_bits(color[0]), to_8_bits(color[1]), to_8_bits(color[2]), m_transparent_color == color ? std::uint8_t { 0 } : std::uint8_t { 255 } };
                    break;
                }

                case ColorType::Palette:
                {
                    const std::uint16_t index = sample(row, first);

                    if (index >= m_palette.size())
                    {
                        throw std::runtime_error(std::format("A pixel uses palette entry {}, but the palette has {}", index, m_palette.size()));
                    }

                    pixel = m_palette[index];
                    break;
                }

                case ColorType::GrayAlpha:
                {
                    const std::uint8_t level = to_8_bits(sample(row, first));

                    pixel = { level, level, level, to_8_bits(sample(row, first + 1)) };
                    break;
                }

                case ColorType::Rgba:
                    pixel = { to_8_bits(sample(row, first)), to_8_bits(sample(row, first + 1)), to_8_bits(sample(row, first + 2)), to_8_bits(sample(row, first + 3)) };
                    break;
            }

            m_pixels[offset]     = std::byte { pixel.r };
            m_pixels[offset + 1] = std::byte { pixel.g };
            m_pixels[offset + 2] = std::byte { pixel.b };
            m_pixels[offset + 3] = std::byte { pixel.a };
        }

        // A chunk type's 4 letters, for messages.
        [[nodiscard]] static std::string type_name(const std::uint32_t type)
        {
            std::string name;

            for (int shift = 24; shift >= 0; shift -= 8)
            {
                const auto letter = static_cast<char>(type >> shift & 0xFF);

                // Damaged files can have anything here, so only printable characters are shown.
                name += letter >= ' ' && letter <= '~' ? letter : '?';
            }

            return name;
        }

        std::uint32_t m_width      { };
        std::uint32_t m_height     { };
        std::uint8_t  m_bit_depth  { };
        std::uint8_t  m_channels   { };
        ColorType     m_color      { };
        bool          m_interlaced { };

        // RGBA for each palette entry, with alpha from the tRNS chunk.
        std::vector<core::rgba8> m_palette;

        // The gray level or RGB color at the image's bit depth that the tRNS chunk makes transparent.
        std::optional<std::array<std::uint16_t, 3>> m_transparent_color;

        std::vector<std::byte>     m_compressed;
        std::vector<std::byte>     m_pixels;
        std::vector<PngFile::text> m_texts;

        // How much more the compressed texts may decompress to.
        std::size_t m_text_bytes_left { MAXIMUM_TEXTS_SIZE };
    };

    // Builds a PNG file's bytes, chunk by chunk.
    class PngWriter
    {
    public:
        PngWriter(const Image& image, const std::span<const PngFile::text> texts)
        {
            for (const std::uint8_t value : SIGNATURE)
            {
                m_bytes.push_back(static_cast<std::byte>(value));
            }

            std::vector<std::byte> header;

            append_uint32(header, static_cast<std::uint32_t>(image.width()));
            append_uint32(header, static_cast<std::uint32_t>(image.height()));

            // 8 bits, RGBA, DEFLATE, the standard filters, not interlaced.
            for (const std::uint8_t value : { std::uint8_t { 8 }, static_cast<std::uint8_t>(ColorType::Rgba), std::uint8_t { 0 }, std::uint8_t { 0 }, std::uint8_t { 0 } })
            {
                header.push_back(static_cast<std::byte>(value));
            }

            write_chunk(HEADER, header);

            for (const PngFile::text& text : texts)
            {
                write_text(text);
            }

            write_chunk(IMAGE_DATA, Zlib::compress(filtered_rows(image)));
            write_chunk(END, { });
        }

        [[nodiscard]] std::span<const std::byte> bytes() const
        {
            return m_bytes;
        }

    private:
        static void append_uint32(std::vector<std::byte>& bytes, const std::uint32_t value)
        {
            for (int shift = 24; shift >= 0; shift -= 8)
            {
                bytes.push_back(static_cast<std::byte>(value >> shift & 0xFF));
            }
        }

        void write_chunk(const std::uint32_t type, const std::span<const std::byte> content)
        {
            append_uint32(m_bytes, static_cast<std::uint32_t>(content.size()));

            const std::size_t start = m_bytes.size();

            append_uint32(m_bytes, type);
            m_bytes.insert(m_bytes.end(), content.begin(), content.end());

            append_uint32(m_bytes, crc32(std::span { m_bytes }.subspan(start)));
        }

        // A zTXt chunk: the keyword, a null byte, the compression method and the compressed content.
        void write_text(const PngFile::text& text)
        {
            if (!is_valid_keyword(text.keyword))
            {
                throw std::runtime_error(std::format("'{}' can't be a PNG text keyword", text.keyword));
            }

            if (text.content.contains('\0'))
            {
                throw std::runtime_error(std::format("The PNG text '{}' has a null character", text.keyword));
            }

            const std::span<const std::byte> keyword = std::as_bytes(std::span { text.keyword });

            std::vector<std::byte> content { keyword.begin(), keyword.end() };

            content.push_back(std::byte { 0 });
            content.push_back(ZLIB_COMPRESSION);

            const std::vector<std::byte> compressed = Zlib::compress(std::as_bytes(std::span { text.content }));

            content.insert(content.end(), compressed.begin(), compressed.end());

            write_chunk(ZIPPED_TEXT, content);
        }

        // Each row with the filter that leaves the smallest bytes, counting bytes above 127 as negative. Small
        // differences repeat more, so they compress better.
        [[nodiscard]] static std::vector<std::byte> filtered_rows(const Image& image)
        {
            const std::size_t row_bytes = static_cast<std::size_t>(image.width()) * Image::BYTES_PER_PIXEL;

            // Each row is a filter byte followed by the row's bytes.
            std::vector<std::byte> filtered;
            filtered.reserve(static_cast<std::size_t>(image.height()) * (1 + row_bytes));

            std::vector<std::uint8_t> previous(row_bytes);
            std::vector<std::uint8_t> row(row_bytes);
            std::vector<std::uint8_t> candidate(row_bytes);
            std::vector<std::uint8_t> best(row_bytes);

            for (int row_index = 0; row_index < image.height(); ++row_index)
            {
                const std::span<const std::byte> source = image.pixels().subspan(static_cast<std::size_t>(row_index) * row_bytes, row_bytes);

                std::ranges::transform(source, row.begin(), [](const std::byte value) { return std::to_integer<std::uint8_t>(value); });

                Filter        best_filter = Filter::None;
                std::uint64_t best_score  = std::numeric_limits<std::uint64_t>::max();

                for (const Filter filter : { Filter::None, Filter::Sub, Filter::Up, Filter::Average, Filter::Paeth })
                {
                    std::uint64_t score = 0;

                    for (std::size_t index = 0; index < row_bytes; ++index)
                    {
                        const std::uint8_t left       = index >= Image::BYTES_PER_PIXEL ? row[index - Image::BYTES_PER_PIXEL] : 0;
                        const std::uint8_t above_left = index >= Image::BYTES_PER_PIXEL ? previous[index - Image::BYTES_PER_PIXEL] : 0;

                        candidate[index] = static_cast<std::uint8_t>(row[index] - prediction(filter, left, previous[index], above_left));
                        score           += static_cast<std::uint64_t>(std::abs(static_cast<std::int8_t>(candidate[index])));
                    }

                    if (score < best_score)
                    {
                        best_score  = score;
                        best_filter = filter;
                        std::swap(best, candidate);
                    }
                }

                // The row goes in as one copy: as_bytes views it as std::byte without converting each value.
                const std::span<const std::byte> best_bytes = std::as_bytes(std::span { best });

                filtered.push_back(static_cast<std::byte>(best_filter));
                filtered.insert(filtered.end(), best_bytes.begin(), best_bytes.end());

                std::swap(previous, row);
            }

            return filtered;
        }

        std::vector<std::byte> m_bytes;
    };
}

PngFile::PngFile(const BinaryFile& file)
    : PngFile(read(file))
{
}

PngFile::PngFile(contents contents)
    : m_image(std::move(contents.image))
    , m_texts(std::move(contents.texts))
{
}

const Image& PngFile::image() const
{
    return m_image;
}

std::span<const PngFile::text> PngFile::texts() const
{
    return m_texts;
}

std::optional<std::string_view> PngFile::find_text(const std::string_view keyword) const
{
    const auto found = std::ranges::find(m_texts, keyword, &text::keyword);

    if (found == m_texts.end())
    {
        return std::nullopt;
    }

    return found->content;
}

void PngFile::write(const Image& image, const std::filesystem::path& path, const std::span<const text> texts)
{
    const PngWriter writer { image, texts };

    const std::span<const std::byte> bytes = writer.bytes();

    // Through a file beside it that then takes its place, so a crash or a full disk never leaves half a PNG.
    try
    {
        platform::FileReplacer { path }.replace({ reinterpret_cast<const char*>(bytes.data()), bytes.size() });
    }
    catch (const std::runtime_error& error)
    {
        throw std::runtime_error(std::format("Failed to write file '{}': {}", Utf8::from_path(path), error.what()));
    }
}

PngFile::contents PngFile::read(const BinaryFile& file)
{
    try
    {
        PngReader reader { file.content() };

        return { .image = reader.take_image(), .texts = reader.take_texts() };
    }
    catch (const std::runtime_error& error)
    {
        throw std::runtime_error(std::format("Failed to read PNG '{}': {}", Utf8::from_path(file.path()), error.what()));
    }
}
