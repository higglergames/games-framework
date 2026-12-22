#include "vorbis_decoder.hpp"

namespace
{
    // The highest sample rate accepted, as audio files go up to. A damaged header can claim billions, which
    // would have the mixer decode a large part of the file for every buffer it plays.
    constexpr int MAXIMUM_SAMPLE_RATE = 192000;

    // The most channels accepted: Vorbis gives no order for more. A header can say 255, and each costs memory and
    // time however little the file holds, so a file of a kilobyte could otherwise take a gigabyte.
    constexpr int MAXIMUM_CHANNELS = 8;

    // Packet types.
    constexpr std::uint32_t IDENTIFICATION_PACKET = 1;
    constexpr std::uint32_t COMMENT_PACKET        = 3;
    constexpr std::uint32_t SETUP_PACKET          = 5;

    // Each codebook starts with "BCV".
    constexpr std::uint32_t CODEBOOK_SYNC = 0x564342;

    // An entry with no codeword.
    constexpr std::uint8_t UNUSED_ENTRY = 0;

    // The most bits an entry count and a dimension count may take together, as libvorbis allows, so a codebook
    // holds fewer than 2^24 values.
    constexpr int MAXIMUM_CODEBOOK_BITS = 24;

    // The most values all the codebooks may hold together, 64 MB of them: a damaged header could otherwise ask
    // for 256 codebooks of the largest size. Real files hold some thousands.
    constexpr std::size_t MAXIMUM_CODEBOOK_VALUES = std::size_t { 1 } << 24;

    // The most entries all the codebooks may have together. Each entry costs a byte for its length and a node of
    // the codeword tree, and a file can give a codebook millions of them in a few bytes, as one run of lengths,
    // so a hostile header of 256 such codebooks could otherwise take gigabytes and minutes to read. Real files
    // have some thousands: a file from libvorbis has 44 codebooks of 5,015 entries in all, the largest of 625.
    // This many, about 200 times that, take at most some megabytes and milliseconds.
    constexpr std::size_t MAXIMUM_CODEBOOK_ENTRIES = std::size_t { 1 } << 20;

    // The largest a codebook's value may be, either side of 0. Decoding adds and multiplies the values some thousands
    // of times, so a damaged header's larger ones could go past a float and give samples that are infinite or not
    // numbers. Real files' values are far smaller.
    constexpr float LARGEST_CODEBOOK_VALUE = 1.0e15f;

    // Floor 1's amplitude range for each of its multipliers.
    constexpr std::array<int, 4> FLOOR_RANGES { 256, 128, 86, 64 };

    // Keeps a floor's points to 15 bits, as libvorbis does. A valid stream's points are always below its range,
    // but a damaged one can push them anywhere, and render_point would then overflow an int.
    constexpr int FLOOR_POINT_MASK = 0x7fff;

    // How many bits hold an integer up to value: ilog in the specification.
    int bits_for(std::uint32_t value)
    {
        int bits = 0;

        while (value > 0)
        {
            ++bits;
            value >>= 1;
        }

        return bits;
    }

    // Vorbis's own packing of a float into 32 bits.
    float unpack_float(const std::uint32_t packed)
    {
        const auto  mantissa = static_cast<float>(packed & 0x1fffff);
        const int   exponent = static_cast<int>((packed & 0x7fe00000) >> 21);
        const float value    = std::ldexp(mantissa, exponent - 788);

        return (packed & 0x80000000) != 0 ? -value : value;
    }

    // The largest number whose dimensions-th power is no more than entries.
    int lookup1_values(const int entries, const int dimensions)
    {
        int values = static_cast<int>(std::floor(std::pow(static_cast<double>(entries), 1.0 / dimensions)));

        // Rounding can land one either side.
        while (std::pow(static_cast<double>(values + 1), dimensions) <= entries)
        {
            ++values;
        }

        while (values > 0 && std::pow(static_cast<double>(values), dimensions) > entries)
        {
            --values;
        }

        return values;
    }

    // The amplitude of each of floor 1's 256 levels, from about -140 dB up to 0 dB: 10^(7 (level - 255) / 256).
    const std::array<float, 256>& inverse_decibels()
    {
        static const std::array<float, 256> table = []
        {
            std::array<float, 256> values { };

            for (std::size_t level = 0; level < values.size(); ++level)
            {
                values[level] = static_cast<float>(std::pow(10.0, 7.0 * (static_cast<double>(level) - 255.0) / 256.0));
            }

            return values;
        }();

        return table;
    }

    // Where floor 1 predicts the point at x, on the line between two points.
    int render_point(const int x0, const int y0, const int x1, const int y1, const int x)
    {
        const int dy     = y1 - y0;
        const int adx    = x1 - x0;
        const int offset = std::abs(dy) * (x - x0) / adx;

        return dy < 0 ? y0 - offset : y0 + offset;
    }

    // Floor 1's integer line from (x0, y0) up to x1, without it, into the levels.
    void render_line(const int x0, const int y0, const int x1, const int y1, const std::span<int> levels)
    {
        const int dy   = y1 - y0;
        const int adx  = x1 - x0;
        const int base = dy / adx;
        const int step = dy < 0 ? base - 1 : base + 1;
        const int ady  = std::abs(dy) - std::abs(base) * adx;
        const int end  = std::min(x1, static_cast<int>(levels.size()));

        int y     = y0;
        int error = 0;

        if (x0 < end)
        {
            levels[static_cast<std::size_t>(x0)] = y;
        }

        for (int x = x0 + 1; x < end; ++x)
        {
            error += ady;

            if (error >= adx)
            {
                error -= adx;
                y     += step;
            }
            else
            {
                y += base;
            }

            levels[static_cast<std::size_t>(x)] = y;
        }
    }

    // The rising half of the Vorbis window over length samples.
    std::vector<float> window_slope(const std::size_t length)
    {
        constexpr double HALF_PI = std::numbers::pi / 2.0;

        std::vector<float> slope(length);

        for (std::size_t index = 0; index < length; ++index)
        {
            const double inner = std::sin((static_cast<double>(index) + 0.5) / static_cast<double>(length) * HALF_PI);

            slope[index] = static_cast<float>(std::sin(HALF_PI * inner * inner));
        }

        return slope;
    }

    void check(const bool condition, const std::string_view message)
    {
        if (!condition)
        {
            throw std::runtime_error(std::format("This Vorbis stream can't be read: {}", message));
        }
    }
}

VorbisDecoder::BitReader::BitReader(const std::span<const std::byte> bytes)
    : m_bytes(bytes)
{
}

std::uint32_t VorbisDecoder::BitReader::read(const int bits)
{
    std::uint32_t value = 0;

    for (int index = 0; index < bits; ++index)
    {
        const std::size_t byte = m_bit / 8;

        if (byte >= m_bytes.size())
        {
            m_ran_out = true;
            return 0;
        }

        const auto bit = (std::to_integer<std::uint32_t>(m_bytes[byte]) >> (m_bit % 8)) & 1;

        value |= bit << index;
        ++m_bit;
    }

    return value;
}

bool VorbisDecoder::BitReader::ran_out() const
{
    return m_ran_out;
}

std::size_t VorbisDecoder::BitReader::bits_left() const
{
    return m_bytes.size() * 8 - std::min(m_bit, m_bytes.size() * 8);
}

VorbisDecoder::VorbisDecoder(std::shared_ptr<const std::vector<std::byte>> file)
    : m_file(std::move(file))
    , m_reader(*m_file)
{
    const std::optional<OggReader::packet> identification = m_reader.next();
    const std::optional<OggReader::packet> comment        = m_reader.next();
    const std::optional<OggReader::packet> setup          = m_reader.next();

    check(identification && comment && setup, "its three header packets aren't all there");

    read_identification(identification->bytes);

    read_comment(comment->bytes);

    read_setup(setup->bytes);

    for (std::size_t size = 0; size < 2; ++size)
    {
        m_transforms[size] = make_transform(m_block_sizes[size]);
        m_slopes[size]     = window_slope(m_block_sizes[size] / 2);
    }

    restart();
}

int VorbisDecoder::channels() const
{
    return m_channels;
}

int VorbisDecoder::sample_rate() const
{
    return m_sample_rate;
}

void VorbisDecoder::restart()
{
    m_reader.rewind();

    // Past the three headers.
    for (int header = 0; header < 3; ++header)
    {
        (void)m_reader.next();
    }

    m_current.assign(static_cast<std::size_t>(m_channels), std::vector<float>(m_block_sizes[1]));
    m_previous.assign(static_cast<std::size_t>(m_channels), std::vector<float>(m_block_sizes[1]));
    m_previous_size = 0;
    m_position      = 0;
    m_start_placed  = false;
}

std::optional<std::size_t> VorbisDecoder::decode(std::vector<float>& samples)
{
    if (!m_start_placed)
    {
        return decode_first_page(samples);
    }

    const std::optional<OggReader::packet> packet = m_reader.next();

    if (!packet)
    {
        return std::nullopt;
    }

    return decode_packet(*packet, samples);
}

std::optional<std::size_t> VorbisDecoder::decode_first_page(std::vector<float>& samples)
{
    m_start_placed = true;

    const std::size_t first = samples.size();

    std::size_t frames = 0;
    bool        any    = false;

    while (const std::optional<OggReader::packet> packet = m_reader.next())
    {
        any = true;

        // The last packet's granule is the stream's end instead, which decode_packet() cuts it to, so a stream of
        // one page starts at its first sample.
        if (packet->granule && !packet->last)
        {
            frames += decode_packet(*packet, samples);

            // The granule is the stream's position after this packet. Fewer than the frames decoded means the
            // stream starts that many frames in, as an encoder writes it to skip its first samples.
            const auto skip = static_cast<std::size_t>(std::clamp<std::int64_t>(static_cast<std::int64_t>(frames) - *packet->granule, 0, static_cast<std::int64_t>(frames)));

            const auto start = samples.begin() + static_cast<std::ptrdiff_t>(first);

            samples.erase(start, start + static_cast<std::ptrdiff_t>(skip * static_cast<std::size_t>(m_channels)));

            // From here on in the granule's terms, so the last packet is cut at the right place, also in a stream
            // that starts later than 0.
            m_position = *packet->granule;

            return frames - skip;
        }

        frames += decode_packet(*packet, samples);

        if (packet->last)
        {
            break;
        }
    }

    if (!any)
    {
        return std::nullopt;
    }

    return frames;
}

std::size_t VorbisDecoder::decode_packet(const OggReader::packet& packet, std::vector<float>& samples)
{
    const std::size_t size = decode_block(packet.bytes);

    if (size == 0)
    {
        return 0;
    }

    std::size_t frames = 0;

    if (m_previous_size != 0)
    {
        // The previous block's right half overlaps this one's left half, with the middles of their overlapping
        // window slopes lined up: from the previous block's middle to this one's.
        const auto        shift = static_cast<std::ptrdiff_t>(size / 4) - static_cast<std::ptrdiff_t>(m_previous_size / 4);
        const std::size_t count = m_previous_size / 4 + size / 4;

        frames = count;

        // The last packet only gives the samples up to the stream's length.
        if (packet.last && packet.granule)
        {
            frames = static_cast<std::size_t>(std::clamp<std::int64_t>(*packet.granule - m_position, 0, static_cast<std::int64_t>(count)));
        }

        const auto        channels = static_cast<std::size_t>(m_channels);
        const std::size_t first    = samples.size();

        samples.resize(first + frames * channels);

        for (std::size_t frame = 0; frame < frames; ++frame)
        {
            const std::size_t    previous_index = m_previous_size / 2 + frame;
            const std::ptrdiff_t current_index  = shift + static_cast<std::ptrdiff_t>(frame);

            for (std::size_t channel = 0; channel < channels; ++channel)
            {
                float value = previous_index < m_previous_size ? m_previous[channel][previous_index] : 0.0f;

                if (current_index >= 0 && static_cast<std::size_t>(current_index) < size)
                {
                    value += m_current[channel][static_cast<std::size_t>(current_index)];
                }

                samples[first + frame * channels + channel] = value;
            }
        }
    }

    m_position += static_cast<std::int64_t>(frames);

    std::swap(m_previous, m_current);
    m_previous_size = size;

    return frames;
}

void VorbisDecoder::read_identification(const std::span<const std::byte> packet)
{
    BitReader reader { packet };

    check(reader.read(8) == IDENTIFICATION_PACKET, "its first packet isn't the identification header");
    check(read_signature(reader), "it isn't Vorbis");

    check(reader.read(32) == 0, "it is a later Vorbis version");

    m_channels    = static_cast<int>(reader.read(8));
    m_sample_rate = static_cast<int>(reader.read(32));

    // The bitrates, which only describe the stream.
    (void)reader.read(32);
    (void)reader.read(32);
    (void)reader.read(32);

    m_block_sizes[0] = std::size_t { 1 } << reader.read(4);
    m_block_sizes[1] = std::size_t { 1 } << reader.read(4);

    check(m_channels > 0 && m_sample_rate > 0, "it has no channels or no sample rate");
    check(m_sample_rate <= MAXIMUM_SAMPLE_RATE, std::format("its sample rate of {} Hz is above {} Hz", m_sample_rate, MAXIMUM_SAMPLE_RATE));
    check(m_channels <= MAXIMUM_CHANNELS, std::format("it has {} channels, more than {}", m_channels, MAXIMUM_CHANNELS));
    check(m_block_sizes[0] >= 64 && m_block_sizes[0] <= m_block_sizes[1] && m_block_sizes[1] <= 8192, "its block sizes aren't valid");
    check(reader.read(1) == 1 && !reader.ran_out(), "its identification header is damaged");
}

// Only checked: the comments, such as the title and artist, aren't used.
void VorbisDecoder::read_comment(const std::span<const std::byte> packet)
{
    BitReader reader { packet };

    check(reader.read(8) == COMMENT_PACKET, "its second packet isn't the comment header");
    check(read_signature(reader), "its comment header is damaged");
}

void VorbisDecoder::read_setup(const std::span<const std::byte> packet)
{
    BitReader reader { packet };

    check(reader.read(8) == SETUP_PACKET, "its third packet isn't the setup header");
    check(read_signature(reader), "its setup header is damaged");

    const std::uint32_t codebook_count = reader.read(8) + 1;
    std::size_t         entries        = 0;
    std::size_t         values         = 0;

    for (std::uint32_t index = 0; index < codebook_count; ++index)
    {
        m_codebooks.push_back(read_codebook(reader, MAXIMUM_CODEBOOK_ENTRIES - entries));

        entries += static_cast<std::size_t>(m_codebooks.back().entries);
        values  += m_codebooks.back().values.size();

        check(values <= MAXIMUM_CODEBOOK_VALUES, "its codebooks hold too many values");
    }

    // Time domain transforms, which are only placeholders.
    const std::uint32_t time_count = reader.read(6) + 1;

    for (std::uint32_t index = 0; index < time_count; ++index)
    {
        check(reader.read(16) == 0, "it has a time domain transform");
    }

    const std::uint32_t floor_count = reader.read(6) + 1;

    for (std::uint32_t index = 0; index < floor_count; ++index)
    {
        check(reader.read(16) == 1, "it uses floor type 0, which isn't supported");

        m_floors.push_back(read_floor(reader));
    }

    const std::uint32_t residue_count = reader.read(6) + 1;

    for (std::uint32_t index = 0; index < residue_count; ++index)
    {
        m_residues.push_back(read_residue(reader));
    }

    const std::uint32_t mapping_count = reader.read(6) + 1;

    for (std::uint32_t index = 0; index < mapping_count; ++index)
    {
        check(reader.read(16) == 0, "it has an unknown mapping type");

        m_mappings.push_back(read_mapping(reader));
    }

    const std::uint32_t mode_count = reader.read(6) + 1;

    for (std::uint32_t index = 0; index < mode_count; ++index)
    {
        mode_setup mode { };

        mode.long_block = reader.read(1) == 1;

        // The window and transform types. Vorbis I only has type 0 of each.
        const std::uint32_t window_type    = reader.read(16);
        const std::uint32_t transform_type = reader.read(16);

        check(window_type == 0 && transform_type == 0, "a mode has a window or transform Vorbis I doesn't have");

        mode.mapping = static_cast<int>(reader.read(8));

        check(static_cast<std::size_t>(mode.mapping) < m_mappings.size(), "a mode has no mapping");

        m_modes.push_back(mode);
    }

    check(reader.read(1) == 1 && !reader.ran_out(), "its setup header is damaged");
}

bool VorbisDecoder::read_signature(BitReader& reader)
{
    // Every letter is read, so the reader ends up past the signature either way.
    bool matches = true;

    for (const char letter : std::string_view { "vorbis" })
    {
        matches = reader.read(8) == static_cast<std::uint32_t>(letter) && matches;
    }

    return matches;
}

VorbisDecoder::codebook VorbisDecoder::read_codebook(BitReader& reader, const std::size_t entries_left) const
{
    check(reader.read(24) == CODEBOOK_SYNC, "a codebook is damaged");

    codebook book;

    book.dimensions = static_cast<int>(reader.read(16));
    book.entries    = static_cast<int>(reader.read(24));

    check(book.dimensions > 0 && book.entries > 0, "a codebook is empty");

    // Keeps entries times dimensions, the number of values, from overflowing or asking for more memory than any
    // real file needs.
    check(bits_for(static_cast<std::uint32_t>(book.dimensions)) + bits_for(static_cast<std::uint32_t>(book.entries)) <= MAXIMUM_CODEBOOK_BITS, "a codebook is too large");

    // Before the entries' lengths and codeword tree are made.
    check(static_cast<std::size_t>(book.entries) <= entries_left, "its codebooks have too many entries");

    // Each entry's codeword length, 0 for none.
    std::vector<std::uint8_t> lengths(static_cast<std::size_t>(book.entries), UNUSED_ENTRY);

    if (reader.read(1) == 0)
    {
        const bool sparse = reader.read(1) == 1;

        for (std::uint8_t& length : lengths)
        {
            if (!sparse || reader.read(1) == 1)
            {
                length = static_cast<std::uint8_t>(reader.read(5) + 1);
            }
        }
    }
    else
    {
        // In order of length: how many entries have each length, from the shortest up.
        std::size_t entry  = 0;
        auto        length = static_cast<std::uint32_t>(reader.read(5) + 1);

        while (entry < lengths.size())
        {
            const std::uint32_t count = reader.read(bits_for(static_cast<std::uint32_t>(lengths.size() - entry)));

            check(entry + count <= lengths.size() && length <= 32 && !reader.ran_out(), "a codebook's lengths are damaged");

            std::fill_n(lengths.begin() + static_cast<std::ptrdiff_t>(entry), count, static_cast<std::uint8_t>(length));

            entry += count;
            ++length;
        }
    }

    // The codewords, each the lowest one free at its length, in order of entry, as a tree read a bit at a time.
    book.tree.push_back({ 0, 0 });

    const auto is_used = [](const std::uint8_t length) { return length != UNUSED_ENTRY; };
    const auto used    = static_cast<std::size_t>(std::ranges::count_if(lengths, is_used));

    if (used == 1)
    {
        // A single codeword is read as one bit, either way.
        const auto entry = static_cast<std::int32_t>(std::ranges::find_if(lengths, is_used) - lengths.begin());

        book.tree[0] = { -(entry + 1), -(entry + 1) };
    }
    else if (used > 1)
    {
        // available[length] is the lowest free codeword of that length, at the top of 32 bits, or 0 if none.
        std::array<std::uint32_t, 33> available { };

        bool first = true;

        for (std::size_t entry = 0; entry < lengths.size(); ++entry)
        {
            const int length = lengths[entry];

            if (length == UNUSED_ENTRY)
            {
                continue;
            }

            std::uint32_t codeword = 0;

            if (first)
            {
                // The first codeword is all zeros, which leaves free the codeword beside it at each length.
                first = false;

                for (int shorter = 1; shorter <= length; ++shorter)
                {
                    available[static_cast<std::size_t>(shorter)] = std::uint32_t { 1 } << (32 - shorter);
                }
            }
            else
            {
                int free_length = length;

                while (free_length > 0 && available[static_cast<std::size_t>(free_length)] == 0)
                {
                    --free_length;
                }

                check(free_length > 0, "a codebook has more codewords than fit");

                codeword = available[static_cast<std::size_t>(free_length)];
                available[static_cast<std::size_t>(free_length)] = 0;

                // Taking a shorter free codeword frees the longer ones beside it on the way down.
                for (int longer = length; longer > free_length; --longer)
                {
                    available[static_cast<std::size_t>(longer)] = codeword + (std::uint32_t { 1 } << (32 - longer));
                }
            }

            std::size_t node = 0;

            for (int bit = 0; bit < length; ++bit)
            {
                const auto direction = static_cast<std::size_t>((codeword >> (31 - bit)) & 1);

                if (bit == length - 1)
                {
                    check(book.tree[node][direction] == 0, "a codebook's codewords overlap");

                    book.tree[node][direction] = -(static_cast<std::int32_t>(entry) + 1);
                    break;
                }

                if (book.tree[node][direction] == 0)
                {
                    book.tree[node][direction] = static_cast<std::int32_t>(book.tree.size());
                    book.tree.push_back({ 0, 0 });
                }

                check(book.tree[node][direction] > 0, "a codebook's codewords overlap");

                node = static_cast<std::size_t>(book.tree[node][direction]);
            }
        }
    }

    const std::uint32_t lookup_type = reader.read(4);

    check(lookup_type <= 2, "a codebook has an unknown lookup type");

    if (lookup_type == 0)
    {
        return book;
    }

    const float minimum    = unpack_float(reader.read(32));
    const float delta      = unpack_float(reader.read(32));
    const int   value_bits = static_cast<int>(reader.read(4)) + 1;
    const bool  sequence   = reader.read(1) == 1;

    const int lookup_values = lookup_type == 1 ? lookup1_values(book.entries, book.dimensions) : book.entries * book.dimensions;

    // Each value takes value_bits of the packet, so a count that can't fit in the rest of it is damaged.
    check(lookup_values > 0, "a codebook has no values");
    check(static_cast<std::size_t>(lookup_values) * static_cast<std::size_t>(value_bits) <= reader.bits_left(), "a codebook is cut off");

    std::vector<std::uint32_t> multiplicands(static_cast<std::size_t>(lookup_values));

    for (std::uint32_t& multiplicand : multiplicands)
    {
        multiplicand = reader.read(value_bits);
    }

    check(!reader.ran_out(), "a codebook is cut off");

    const auto dimensions = static_cast<std::size_t>(book.dimensions);

    book.values.resize(static_cast<std::size_t>(book.entries) * dimensions);

    for (std::size_t entry = 0; entry < static_cast<std::size_t>(book.entries); ++entry)
    {
        float       last    = 0.0f;
        std::size_t divisor = 1;

        for (std::size_t dimension = 0; dimension < dimensions; ++dimension)
        {
            // Type 1 shares its values between entries, as the digits of the entry's number; type 2 gives each
            // entry its own.
            const std::size_t offset = lookup_type == 1 ? (entry / divisor) % static_cast<std::size_t>(lookup_values) : entry * dimensions + dimension;
            const float       value  = static_cast<float>(multiplicands[offset]) * delta + minimum + last;

            // Not a number fails this too.
            check(std::abs(value) <= LARGEST_CODEBOOK_VALUE, "a codebook's values are damaged");

            book.values[entry * dimensions + dimension] = value;

            if (sequence)
            {
                last = value;
            }

            divisor *= static_cast<std::size_t>(lookup_values);
        }
    }

    return book;
}

VorbisDecoder::floor_setup VorbisDecoder::read_floor(BitReader& reader) const
{
    floor_setup floor { };

    const std::uint32_t partitions = reader.read(5);
    int                 classes    = 0;

    for (std::uint32_t index = 0; index < partitions; ++index)
    {
        floor.partition_classes.push_back(static_cast<int>(reader.read(4)));
        classes = std::max(classes, floor.partition_classes.back() + 1);
    }

    for (int index = 0; index < classes; ++index)
    {
        floor.class_dimensions.push_back(static_cast<int>(reader.read(3)) + 1);
        floor.class_subclasses.push_back(static_cast<int>(reader.read(2)));
        floor.class_masterbooks.push_back(floor.class_subclasses.back() != 0 ? static_cast<int>(reader.read(8)) : -1);

        // The book numbers index the codebooks when audio is decoded, so a damaged one is caught here.
        check(floor.class_masterbooks.back() < static_cast<int>(m_codebooks.size()), "a floor has no masterbook");

        std::array<int, 8> books { };
        books.fill(-1);

        for (int subclass = 0; subclass < (1 << floor.class_subclasses.back()); ++subclass)
        {
            books[static_cast<std::size_t>(subclass)] = static_cast<int>(reader.read(8)) - 1;

            check(books[static_cast<std::size_t>(subclass)] < static_cast<int>(m_codebooks.size()), "a floor has no codebook");
        }

        floor.subclass_books.push_back(books);
    }

    floor.multiplier = static_cast<int>(reader.read(2)) + 1;

    const int range_bits = static_cast<int>(reader.read(4));

    floor.x = { 0, 1 << range_bits };

    for (const int partition_class : floor.partition_classes)
    {
        for (int dimension = 0; dimension < floor.class_dimensions[static_cast<std::size_t>(partition_class)]; ++dimension)
        {
            floor.x.push_back(static_cast<int>(reader.read(range_bits)));
        }
    }

    check(floor.x.size() <= 65 && !reader.ran_out(), "a floor is damaged");

    floor.sorted.resize(floor.x.size());
    std::iota(floor.sorted.begin(), floor.sorted.end(), std::size_t { 0 });
    std::ranges::stable_sort(floor.sorted, { }, [&floor](const std::size_t index) { return floor.x[index]; });

    floor.low_neighbour.resize(floor.x.size());
    floor.high_neighbour.resize(floor.x.size());

    for (std::size_t index = 2; index < floor.x.size(); ++index)
    {
        std::size_t low  = 0;
        std::size_t high = 1;

        for (std::size_t other = 0; other < index; ++other)
        {
            if (floor.x[other] < floor.x[index] && floor.x[other] > floor.x[low])
            {
                low = other;
            }

            if (floor.x[other] > floor.x[index] && floor.x[other] < floor.x[high])
            {
                high = other;
            }
        }

        floor.low_neighbour[index]  = low;
        floor.high_neighbour[index] = high;
    }

    return floor;
}

VorbisDecoder::residue_setup VorbisDecoder::read_residue(BitReader& reader) const
{
    residue_setup residue { };

    residue.type = static_cast<int>(reader.read(16));

    check(residue.type <= 2, "it has an unknown residue type");

    residue.begin           = reader.read(24);
    residue.end             = reader.read(24);
    residue.partition_size  = reader.read(24) + 1;
    residue.classifications = static_cast<int>(reader.read(6)) + 1;
    residue.classbook       = static_cast<int>(reader.read(8));

    check(static_cast<std::size_t>(residue.classbook) < m_codebooks.size(), "a residue has no classbook");

    std::vector<std::uint32_t> cascades;

    for (int index = 0; index < residue.classifications; ++index)
    {
        const std::uint32_t low  = reader.read(3);
        const std::uint32_t high = reader.read(1) == 1 ? reader.read(5) : 0;

        cascades.push_back(high * 8 + low);
    }

    for (const std::uint32_t cascade : cascades)
    {
        std::array<int, 8> books { };

        for (std::size_t pass = 0; pass < books.size(); ++pass)
        {
            books[pass] = (cascade & (1u << pass)) != 0 ? static_cast<int>(reader.read(8)) : -1;

            check(books[pass] < static_cast<int>(m_codebooks.size()), "a residue has no codebook");
        }

        residue.books.push_back(books);
    }

    check(!reader.ran_out(), "a residue is damaged");

    return residue;
}

VorbisDecoder::mapping_setup VorbisDecoder::read_mapping(BitReader& reader) const
{
    mapping_setup mapping { };

    const int submaps      = reader.read(1) == 1 ? static_cast<int>(reader.read(4)) + 1 : 1;
    const int channel_bits = bits_for(static_cast<std::uint32_t>(m_channels - 1));

    if (reader.read(1) == 1)
    {
        const std::uint32_t steps = reader.read(8) + 1;

        for (std::uint32_t step = 0; step < steps; ++step)
        {
            const auto magnitude = static_cast<int>(reader.read(channel_bits));
            const auto angle     = static_cast<int>(reader.read(channel_bits));

            check(magnitude != angle && magnitude < m_channels && angle < m_channels, "a mapping couples channels that aren't there");

            mapping.coupling.emplace_back(magnitude, angle);
        }
    }

    check(reader.read(2) == 0, "a mapping is damaged");

    mapping.channel_submaps.assign(static_cast<std::size_t>(m_channels), 0);

    if (submaps > 1)
    {
        for (int& submap : mapping.channel_submaps)
        {
            submap = static_cast<int>(reader.read(4));

            check(submap < submaps, "a mapping's channel has no submap");
        }
    }

    for (int submap = 0; submap < submaps; ++submap)
    {
        // A time configuration, which is unused.
        (void)reader.read(8);

        mapping.submap_floors.push_back(static_cast<int>(reader.read(8)));
        mapping.submap_residues.push_back(static_cast<int>(reader.read(8)));

        check(static_cast<std::size_t>(mapping.submap_floors.back()) < m_floors.size() && static_cast<std::size_t>(mapping.submap_residues.back()) < m_residues.size(), "a mapping has no floor or residue");
    }

    return mapping;
}

int VorbisDecoder::decode_entry(BitReader& reader, const codebook& book)
{
    std::size_t node = 0;

    while (true)
    {
        const std::uint32_t bit = reader.read(1);

        if (reader.ran_out())
        {
            return -1;
        }

        const std::int32_t next = book.tree[node][bit];

        if (next < 0)
        {
            return -next - 1;
        }

        if (next == 0)
        {
            return -1;
        }

        node = static_cast<std::size_t>(next);
    }
}

bool VorbisDecoder::read_floor_points(BitReader& reader, const floor_setup& floor, std::vector<int>& points) const
{
    if (reader.read(1) == 0)
    {
        return false;
    }

    const int range      = FLOOR_RANGES[static_cast<std::size_t>(floor.multiplier - 1)];
    const int range_bits = bits_for(static_cast<std::uint32_t>(range - 1));

    points.assign(floor.x.size(), 0);

    points[0] = static_cast<int>(reader.read(range_bits));
    points[1] = static_cast<int>(reader.read(range_bits));

    std::size_t offset = 2;

    for (const int partition_class : floor.partition_classes)
    {
        const auto class_index = static_cast<std::size_t>(partition_class);
        const int  dimensions  = floor.class_dimensions[class_index];
        const int  bits        = floor.class_subclasses[class_index];
        const int  mask        = (1 << bits) - 1;

        int value = 0;

        if (bits > 0)
        {
            value = decode_entry(reader, m_codebooks[static_cast<std::size_t>(floor.class_masterbooks[class_index])]);

            if (value < 0)
            {
                return false;
            }
        }

        for (int dimension = 0; dimension < dimensions; ++dimension)
        {
            const int book = floor.subclass_books[class_index][static_cast<std::size_t>(value & mask)];

            value >>= bits;

            if (book >= 0)
            {
                const int entry = decode_entry(reader, m_codebooks[static_cast<std::size_t>(book)]);

                if (entry < 0)
                {
                    return false;
                }

                points[offset] = entry;
            }

            ++offset;
        }
    }

    return !reader.ran_out();
}

void VorbisDecoder::synthesize_floor(const floor_setup& floor, const std::vector<int>& points, const std::span<float> curve) const
{
    const int range = FLOOR_RANGES[static_cast<std::size_t>(floor.multiplier - 1)];

    std::vector<int>  final_points(points.size());
    std::vector<bool> used(points.size());

    final_points[0] = points[0];
    final_points[1] = points[1];
    used[0]         = true;
    used[1]         = true;

    // Each point is coded as how far it is from where its neighbours predict it.
    for (std::size_t index = 2; index < points.size(); ++index)
    {
        const std::size_t low  = floor.low_neighbour[index];
        const std::size_t high = floor.high_neighbour[index];

        const int predicted = render_point(floor.x[low], final_points[low], floor.x[high], final_points[high], floor.x[index]);
        const int value     = points[index];
        const int high_room = range - predicted;
        const int low_room  = predicted;
        const int room      = 2 * std::min(high_room, low_room);

        if (value == 0)
        {
            final_points[index] = predicted;
            continue;
        }

        used[low]   = true;
        used[high]  = true;
        used[index] = true;

        if (value >= room)
        {
            final_points[index] = high_room > low_room ? value - low_room + predicted : predicted - value + high_room - 1;
        }
        else
        {
            final_points[index] = value % 2 == 1 ? predicted - (value + 1) / 2 : predicted + value / 2;
        }

        final_points[index] &= FLOOR_POINT_MASK;
    }

    // Straight lines between the points that count, from left to right, in levels.
    std::vector<int> levels(curve.size());

    int left_x = 0;
    int left_y = final_points[floor.sorted[0]] * floor.multiplier;

    for (std::size_t order = 1; order < floor.sorted.size(); ++order)
    {
        const std::size_t index = floor.sorted[order];

        if (!used[index])
        {
            continue;
        }

        const int right_x = floor.x[index];
        const int right_y = final_points[index] * floor.multiplier;

        if (right_x > left_x)
        {
            render_line(left_x, left_y, right_x, right_y, levels);
        }

        left_x = right_x;
        left_y = right_y;
    }

    for (auto x = static_cast<std::size_t>(std::max(left_x, 0)); x < levels.size(); ++x)
    {
        levels[x] = left_y;
    }

    const std::array<float, 256>& amplitudes = inverse_decibels();

    for (std::size_t x = 0; x < curve.size(); ++x)
    {
        curve[x] = amplitudes[static_cast<std::size_t>(std::clamp(levels[x], 0, 255))];
    }
}

void VorbisDecoder::read_residue_vectors(BitReader& reader, const residue_setup& residue, const std::span<std::vector<float>* const> vectors, const std::vector<bool>& skip, const std::size_t half) const
{
    // Type 2 codes all the channels as one vector, interleaved, and types 0 and 1 code each on its own.
    const bool        interleaved = residue.type == 2;
    const std::size_t channels    = vectors.size();
    const std::size_t size        = interleaved ? half * channels : half;
    const std::size_t begin       = std::min(residue.begin, size);
    const std::size_t end         = std::min(residue.end, size);

    if (end <= begin || channels == 0)
    {
        return;
    }

    std::vector<float>               joined;
    std::vector<std::vector<float>*> targets;
    std::vector<bool>                target_skip;

    if (interleaved)
    {
        if (std::ranges::all_of(skip, [](const bool skipped) { return skipped; }))
        {
            return;
        }

        joined.assign(size, 0.0f);
        targets     = { &joined };
        target_skip = { false };
    }
    else
    {
        targets.assign(vectors.begin(), vectors.end());
        target_skip = skip;
    }

    const codebook&   classbook  = m_codebooks[static_cast<std::size_t>(residue.classbook)];
    const auto        per_word   = static_cast<std::size_t>(classbook.dimensions);
    const std::size_t partitions = (end - begin) / residue.partition_size;

    // Each partition's classification, per vector.
    std::vector<std::vector<int>> classes(targets.size(), std::vector<int>(partitions + per_word, 0));

    bool ran_out = false;

    for (std::size_t pass = 0; pass < 8 && !ran_out; ++pass)
    {
        std::size_t partition = 0;

        while (partition < partitions && !ran_out)
        {
            if (pass == 0)
            {
                for (std::size_t target = 0; target < targets.size() && !ran_out; ++target)
                {
                    if (target_skip[target])
                    {
                        continue;
                    }

                    int word = decode_entry(reader, classbook);

                    if (word < 0)
                    {
                        ran_out = true;
                        break;
                    }

                    for (std::size_t digit = per_word; digit-- > 0;)
                    {
                        classes[target][partition + digit] = word % residue.classifications;
                        word                              /= residue.classifications;
                    }
                }
            }

            for (std::size_t word = 0; word < per_word && partition < partitions && !ran_out; ++word, ++partition)
            {
                for (std::size_t target = 0; target < targets.size() && !ran_out; ++target)
                {
                    if (target_skip[target])
                    {
                        continue;
                    }

                    const int book_index = residue.books[static_cast<std::size_t>(classes[target][partition])][pass];

                    if (book_index < 0)
                    {
                        continue;
                    }

                    const codebook&     book       = m_codebooks[static_cast<std::size_t>(book_index)];
                    const auto          dimensions = static_cast<std::size_t>(book.dimensions);
                    std::vector<float>& vector     = *targets[target];
                    const std::size_t   offset     = begin + partition * residue.partition_size;

                    if (book.values.empty())
                    {
                        ran_out = true;
                        break;
                    }

                    if (residue.type == 0)
                    {
                        // Each codeword's values are spread through the partition, step apart.
                        const std::size_t step = residue.partition_size / dimensions;

                        for (std::size_t index = 0; index < step; ++index)
                        {
                            const int entry = decode_entry(reader, book);

                            if (entry < 0)
                            {
                                ran_out = true;
                                break;
                            }

                            for (std::size_t dimension = 0; dimension < dimensions; ++dimension)
                            {
                                vector[offset + index + dimension * step] += book.values[static_cast<std::size_t>(entry) * dimensions + dimension];
                            }
                        }
                    }
                    else
                    {
                        // Each codeword's values follow each other.
                        std::size_t index = 0;

                        while (index < residue.partition_size)
                        {
                            const int entry = decode_entry(reader, book);

                            if (entry < 0)
                            {
                                ran_out = true;
                                break;
                            }

                            for (std::size_t dimension = 0; dimension < dimensions && index < residue.partition_size; ++dimension, ++index)
                            {
                                vector[offset + index] += book.values[static_cast<std::size_t>(entry) * dimensions + dimension];
                            }
                        }
                    }
                }
            }
        }
    }

    if (interleaved)
    {
        for (std::size_t index = 0; index < half; ++index)
        {
            for (std::size_t channel = 0; channel < channels; ++channel)
            {
                (*vectors[channel])[index] = joined[index * channels + channel];
            }
        }
    }
}

std::size_t VorbisDecoder::decode_block(const std::span<const std::byte> packet)
{
    BitReader reader { packet };

    // Not an audio packet.
    if (reader.read(1) != 0)
    {
        return 0;
    }

    const auto mode_index = static_cast<std::size_t>(reader.read(bits_for(static_cast<std::uint32_t>(m_modes.size() - 1))));

    if (mode_index >= m_modes.size() || reader.ran_out())
    {
        return 0;
    }

    const mode_setup&    mode    = m_modes[mode_index];
    const mapping_setup& mapping = m_mappings[static_cast<std::size_t>(mode.mapping)];
    const std::size_t    size    = m_block_sizes[mode.long_block ? 1 : 0];
    const std::size_t    half    = size / 2;

    // A long block next to a short one overlaps it with a short slope.
    bool previous_long = true;
    bool next_long     = true;

    if (mode.long_block)
    {
        previous_long = reader.read(1) == 1;
        next_long     = reader.read(1) == 1;
    }

    const auto channels = static_cast<std::size_t>(m_channels);

    const auto floor_of = [this, &mapping](const std::size_t channel) -> const floor_setup&
    {
        return m_floors[static_cast<std::size_t>(mapping.submap_floors[static_cast<std::size_t>(mapping.channel_submaps[channel])])];
    };

    // The floor's points, then the residue, per channel.
    std::vector<std::vector<int>> points(channels);
    std::vector<bool>             has_floor(channels);

    for (std::size_t channel = 0; channel < channels; ++channel)
    {
        has_floor[channel] = read_floor_points(reader, floor_of(channel), points[channel]);
    }

    // A coupled pair is decoded if either of its channels has anything.
    std::vector<bool> has_residue = has_floor;

    for (const auto& [magnitude, angle] : mapping.coupling)
    {
        if (has_residue[static_cast<std::size_t>(magnitude)] || has_residue[static_cast<std::size_t>(angle)])
        {
            has_residue[static_cast<std::size_t>(magnitude)] = true;
            has_residue[static_cast<std::size_t>(angle)]     = true;
        }
    }

    std::vector<std::vector<float>> spectra(channels, std::vector<float>(half, 0.0f));

    for (std::size_t submap = 0; submap < mapping.submap_floors.size(); ++submap)
    {
        std::vector<std::vector<float>*> vectors;
        std::vector<bool>                skip;

        for (std::size_t channel = 0; channel < channels; ++channel)
        {
            if (static_cast<std::size_t>(mapping.channel_submaps[channel]) == submap)
            {
                vectors.push_back(&spectra[channel]);
                skip.push_back(!has_residue[channel]);
            }
        }

        read_residue_vectors(reader, m_residues[static_cast<std::size_t>(mapping.submap_residues[submap])], vectors, skip, half);
    }

    // Undoing the coupling, last pair first.
    for (auto pair = mapping.coupling.rbegin(); pair != mapping.coupling.rend(); ++pair)
    {
        std::vector<float>& magnitudes = spectra[static_cast<std::size_t>(pair->first)];
        std::vector<float>& angles     = spectra[static_cast<std::size_t>(pair->second)];

        for (std::size_t index = 0; index < half; ++index)
        {
            const float magnitude = magnitudes[index];
            const float angle     = angles[index];

            if (magnitude > 0.0f)
            {
                if (angle > 0.0f)
                {
                    angles[index] = magnitude - angle;
                }
                else
                {
                    angles[index]     = magnitude;
                    magnitudes[index] = magnitude + angle;
                }
            }
            else if (angle > 0.0f)
            {
                angles[index] = magnitude + angle;
            }
            else
            {
                angles[index]     = magnitude;
                magnitudes[index] = magnitude - angle;
            }
        }
    }

    // The floor curve times the residue, back into samples, windowed.
    const std::size_t left_size  = previous_long ? size : m_block_sizes[0];
    const std::size_t right_size = next_long ? size : m_block_sizes[0];

    const std::size_t left_begin  = size / 4 - left_size / 4;
    const std::size_t left_end    = size / 4 + left_size / 4;
    const std::size_t right_begin = size * 3 / 4 - right_size / 4;
    const std::size_t right_end   = size * 3 / 4 + right_size / 4;

    const std::vector<float>& left_slope  = m_slopes[left_size == m_block_sizes[1] ? 1 : 0];
    const std::vector<float>& right_slope = m_slopes[right_size == m_block_sizes[1] ? 1 : 0];

    std::vector<float> curve(half);

    for (std::size_t channel = 0; channel < channels; ++channel)
    {
        std::vector<float>& output = m_current[channel];

        if (!has_floor[channel])
        {
            std::fill_n(output.begin(), size, 0.0f);
            continue;
        }

        synthesize_floor(floor_of(channel), points[channel], curve);

        for (std::size_t index = 0; index < half; ++index)
        {
            spectra[channel][index] *= curve[index];
        }

        inverse_mdct(m_transforms[mode.long_block ? 1 : 0], spectra[channel], std::span { output }.first(size));

        for (std::size_t index = 0; index < size; ++index)
        {
            if (index < left_begin || index >= right_end)
            {
                output[index] = 0.0f;
            }
            else if (index < left_end)
            {
                output[index] *= left_slope[index - left_begin];
            }
            else if (index >= right_begin)
            {
                output[index] *= right_slope[right_end - 1 - index];
            }
        }
    }

    return size;
}

VorbisDecoder::transform VorbisDecoder::make_transform(const std::size_t size)
{
    // The inverse MDCT of size samples from size / 2 coefficients is a DCT-IV of size / 2, which is worked out
    // with a complex FFT of size / 4 and twiddle factors before and after it.
    const std::size_t coefficients = size / 2;
    const std::size_t points       = size / 4;

    constexpr double PI = std::numbers::pi;

    transform transform;

    transform.size = size;

    for (std::size_t index = 0; index < points; ++index)
    {
        const auto k = static_cast<double>(index);
        const auto m = static_cast<double>(coefficients);

        transform.pre_twiddle.push_back(std::polar(1.0f, static_cast<float>(-PI * (4.0 * k + 1.0) / (4.0 * m))));
        transform.post_twiddle.push_back(std::polar(1.0f, static_cast<float>(-PI * k / m)));
        transform.roots.push_back(std::polar(1.0f, static_cast<float>(-2.0 * PI * k / static_cast<double>(points))));
    }

    const int bits = std::countr_zero(points);

    for (std::size_t index = 0; index < points; ++index)
    {
        std::size_t reversed = 0;

        for (int bit = 0; bit < bits; ++bit)
        {
            reversed |= ((index >> bit) & 1) << (bits - 1 - bit);
        }

        transform.bit_reversed.push_back(reversed);
    }

    return transform;
}

void VorbisDecoder::inverse_mdct(const transform& transform, const std::span<const float> coefficients, const std::span<float> output) const
{
    const std::size_t m = transform.size / 2;
    const std::size_t n = transform.size / 4;

    std::vector<std::complex<float>> values(n);

    // Pairs of coefficients from both ends, twiddled, in bit-reversed order for the FFT.
    for (std::size_t index = 0; index < n; ++index)
    {
        values[transform.bit_reversed[index]] = std::complex<float> { coefficients[2 * index], coefficients[m - 1 - 2 * index] } * transform.pre_twiddle[index];
    }

    for (std::size_t length = 2; length <= n; length *= 2)
    {
        const std::size_t root_step = n / length;

        for (std::size_t start = 0; start < n; start += length)
        {
            for (std::size_t index = 0; index < length / 2; ++index)
            {
                const std::complex<float> odd  = values[start + index + length / 2] * transform.roots[index * root_step];
                const std::complex<float> even = values[start + index];

                values[start + index]              = even + odd;
                values[start + index + length / 2] = even - odd;
            }
        }
    }

    // The DCT-IV's outputs, from both ends.
    std::vector<float> dct(m);

    for (std::size_t index = 0; index < n; ++index)
    {
        const std::complex<float> value = values[index] * transform.post_twiddle[index];

        dct[2 * index]         = value.real();
        dct[m - 1 - 2 * index] = -value.imag();
    }

    // The inverse MDCT's output is the DCT-IV's, mirrored and negated in its quarters.
    for (std::size_t index = 0; index < transform.size; ++index)
    {
        if (index < m / 2)
        {
            output[index] = dct[index + m / 2];
        }
        else if (index < 3 * m / 2)
        {
            output[index] = -dct[3 * m / 2 - 1 - index];
        }
        else
        {
            output[index] = -dct[index - 3 * m / 2];
        }
    }
}
