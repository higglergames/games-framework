#include "zlib.hpp"

namespace
{
    // The longest Huffman code DEFLATE allows, in bits.
    constexpr auto MAXIMUM_CODE_LENGTH = 15;

    // The longest Huffman code that is looked up in a table, in bits. Longer ones are rare, and a table for them
    // would take 32 times as long to fill, for every block.
    constexpr auto TABLE_CODE_LENGTH = 10;

    // Lengths 3 to 258 are coded as symbols 257 to 285, each a base length plus a number of extra bits.
    constexpr std::array<std::uint16_t, 29> LENGTH_BASES      { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    constexpr std::array<std::uint8_t, 29>  LENGTH_EXTRA_BITS { 0, 0, 0, 0, 0, 0, 0, 0,  1,  1,  1,  1,  2,  2,  2,  2,  3,  3,  3,  3,  4,  4,  4,   4,   5,   5,   5,   5,   0 };

    // Distances 1 to 32768 are coded as symbols 0 to 29 in the same way.
    constexpr std::array<std::uint16_t, 30> DISTANCE_BASES      { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    constexpr std::array<std::uint8_t, 30>  DISTANCE_EXTRA_BITS { 0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,   6,   6,   7,   7,   8,   8,    9,    9,   10,   10,   11,   11,   12,    12,    13,    13 };

    // A dynamic block sends its code length code's lengths in this order, so the rarely used ones can be left
    // off the end.
    constexpr std::array<std::uint8_t, 19> CODE_LENGTH_ORDER { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };

    constexpr std::uint16_t END_OF_BLOCK = 256;

    // The code lengths of the Huffman codes the DEFLATE standard fixes, for literals and lengths, and for
    // distances.
    constexpr auto FIXED_LITERAL_LENGTHS = []
    {
        std::array<std::uint8_t, 288> lengths { };

        std::fill(lengths.begin(),       lengths.begin() + 144, std::uint8_t { 8 });
        std::fill(lengths.begin() + 144, lengths.begin() + 256, std::uint8_t { 9 });
        std::fill(lengths.begin() + 256, lengths.begin() + 280, std::uint8_t { 7 });
        std::fill(lengths.begin() + 280, lengths.end(),         std::uint8_t { 8 });

        return lengths;
    }();

    constexpr auto FIXED_DISTANCE_LENGTHS = []
    {
        std::array<std::uint8_t, 30> lengths { };
        lengths.fill(5);

        return lengths;
    }();

    // The zlib header's compression method, DEFLATE, and the largest window it allows, 32 KB.
    constexpr std::uint8_t DEFLATE_METHOD     = 8;
    constexpr std::uint8_t LARGEST_WINDOW_LOG = 7;

    // The most bytes one byte of DEFLATE data can decompress to. A run of 258 bytes, the longest, takes at least
    // two bits: one for its length's code and one for its distance's.
    constexpr std::size_t LARGEST_EXPANSION = 258 * 4;

    // The header the compressor writes: DEFLATE with a 32 KB window (0x78), marked as the default level (0x9C).
    constexpr std::uint8_t HEADER_METHOD = 0x78;
    constexpr std::uint8_t HEADER_FLAGS  = 0x9C;

    // The LZ77 window: how far back a repeat can be found.
    constexpr std::size_t WINDOW_SIZE = 32768;

    constexpr std::size_t MINIMUM_MATCH = 3;
    constexpr std::size_t MAXIMUM_MATCH = 258;

    // How many earlier places with the same 3 bytes are tried for each match. More finds longer matches, slower.
    constexpr int MAXIMUM_CHAIN = 128;

    // The most bytes one stored block holds, as its length has 16 bits.
    constexpr std::size_t LARGEST_STORED_BLOCK = 65535;

    // A stored block's header, once aligned to a byte: its length and the length's complement, 2 bytes each.
    constexpr std::size_t STORED_BLOCK_HEADER = 4;

    constexpr int         HASH_BITS = 15;
    constexpr std::size_t HASH_SIZE = std::size_t { 1 } << HASH_BITS;

    // Adler-32, the checksum zlib keeps of the uncompressed data.
    [[nodiscard]] std::uint32_t adler32(const std::span<const std::byte> data)
    {
        constexpr std::uint32_t MODULUS = 65521;

        // The largest number of bytes that can be added before the sums could overflow 32 bits.
        constexpr std::size_t BLOCK = 5552;

        std::uint32_t low  = 1;
        std::uint32_t high = 0;

        for (std::size_t start = 0; start < data.size(); start += BLOCK)
        {
            for (const std::byte value : data.subspan(start, std::min(BLOCK, data.size() - start)))
            {
                low  += std::to_integer<std::uint32_t>(value);
                high += low;
            }

            low  %= MODULUS;
            high %= MODULUS;
        }

        return high << 16 | low;
    }

    // The lowest length bits of code in the opposite order. Huffman codes are stored from their highest bit,
    // while everything else in DEFLATE is stored from the lowest.
    [[nodiscard]] std::uint32_t reverse_bits(std::uint32_t code, const int length)
    {
        std::uint32_t reversed = 0;

        for (int bit = 0; bit < length; ++bit)
        {
            reversed = reversed << 1 | (code & 1);
            code   >>= 1;
        }

        return reversed;
    }

    // Reads bits from the lowest bit of each byte up, as DEFLATE stores them.
    class BitReader
    {
    public:
        explicit BitReader(const std::span<const std::byte> data)
            : m_data(data)
        {
        }

        // The next count bits, up to 32, as a number with the first bit lowest.
        [[nodiscard]] std::uint32_t read_bits(const int count)
        {
            const std::uint32_t bits = peek_bits(count);

            consume(count);

            return bits;
        }

        // The next count bits without moving past them. Past the end of the data they are 0, so a Huffman
        // lookup near the end works; consume() catches reading too far.
        [[nodiscard]] std::uint32_t peek_bits(const int count)
        {
            refill();

            return static_cast<std::uint32_t>(m_buffer & ((std::uint64_t { 1 } << count) - 1));
        }

        void consume(const int count)
        {
            refill();

            if (count > m_buffered)
            {
                throw std::runtime_error("The compressed data ends early");
            }

            m_buffer  >>= count;
            m_buffered -= count;
        }

        // Skips to the start of the next byte, as stored blocks and the checksum begin on one.
        void align_to_byte()
        {
            consume(m_buffered % 8);
        }

        // Appends the next count bytes to output as they are. The reader must be at the start of a byte.
        void copy_bytes(std::vector<std::byte>& output, std::size_t count)
        {
            // The bytes already taken into the buffer come first.
            while (count > 0 && m_buffered >= 8)
            {
                output.push_back(static_cast<std::byte>(m_buffer & 0xFF));

                m_buffer  >>= 8;
                m_buffered -= 8;
                --count;
            }

            if (count > m_data.size() - m_position)
            {
                throw std::runtime_error("The compressed data ends early");
            }

            const std::span<const std::byte> bytes = m_data.subspan(m_position, count);

            output.insert(output.end(), bytes.begin(), bytes.end());
            m_position += count;
        }

    private:
        // Tops the buffer up with whole bytes, as long as they fit.
        void refill()
        {
            while (m_buffered <= 56 && m_position < m_data.size())
            {
                m_buffer   |= std::to_integer<std::uint64_t>(m_data[m_position++]) << m_buffered;
                m_buffered += 8;
            }
        }

        std::span<const std::byte> m_data;
        std::size_t                m_position { };

        // Bits read from the data but not used yet, the next one lowest.
        std::uint64_t m_buffer   { };
        int           m_buffered { };
    };

    // Turns the bits of a canonical Huffman code back into symbols, from the code length of each symbol.
    class HuffmanDecoder
    {
    public:
        explicit HuffmanDecoder(const std::span<const std::uint8_t> lengths)
        {
            std::array<int, MAXIMUM_CODE_LENGTH + 1> counts { };

            for (const std::uint8_t length : lengths)
            {
                if (length > MAXIMUM_CODE_LENGTH)
                {
                    throw std::runtime_error(std::format("A Huffman code is {} bits long", length));
                }

                ++counts[length];
                m_longest = std::max(m_longest, static_cast<int>(length));
            }

            // Each length can only hold as many codes as the shorter ones left free. Fewer is allowed, which a
            // block with a single distance code needs.
            int free_codes = 1;

            for (int length = 1; length <= MAXIMUM_CODE_LENGTH; ++length)
            {
                free_codes = free_codes * 2 - counts[length];

                if (free_codes < 0)
                {
                    throw std::runtime_error("A Huffman code has more codes than its lengths allow");
                }
            }

            // Codes of each length follow on from the shorter ones, in symbol order.
            std::array<std::uint32_t, MAXIMUM_CODE_LENGTH + 1> next_code { };

            std::uint32_t code  = 0;
            std::uint32_t place = 0;
            counts[0]           = 0;

            for (int length = 1; length <= MAXIMUM_CODE_LENGTH; ++length)
            {
                code              = (code + static_cast<std::uint32_t>(counts[length - 1])) << 1;
                next_code[length] = code;

                m_groups[length] = { .first_code = code, .count = static_cast<std::uint32_t>(counts[length]), .first_place = place };
                place           += m_groups[length].count;
            }

            m_symbols.resize(place);

            // A table of every bit pattern of the longest code it holds: a code shorter than that fills every entry
            // that starts with it.
            m_table_bits = std::min(m_longest, TABLE_CODE_LENGTH);
            m_table.resize(std::size_t { 1 } << m_table_bits);

            for (std::size_t symbol = 0; symbol < lengths.size(); ++symbol)
            {
                const int length = lengths[symbol];

                if (length == 0)
                {
                    continue;
                }

                const std::uint32_t symbol_code = next_code[length]++;
                const group&        same_length = m_groups[length];

                m_symbols[same_length.first_place + symbol_code - same_length.first_code] = static_cast<std::uint16_t>(symbol);

                if (length > m_table_bits)
                {
                    continue;
                }

                const std::uint32_t reversed = reverse_bits(symbol_code, length);

                for (std::size_t index = reversed; index < m_table.size(); index += std::size_t { 1 } << length)
                {
                    m_table[index] = { .symbol = static_cast<std::uint16_t>(symbol), .length = static_cast<std::uint8_t>(length) };
                }
            }
        }

        [[nodiscard]] std::uint16_t decode(BitReader& reader) const
        {
            const std::uint32_t bits  = reader.peek_bits(m_longest);
            const entry&        found = m_table[bits & ((std::uint32_t { 1 } << m_table_bits) - 1)];

            if (found.length == 0)
            {
                return decode_long(reader, bits);
            }

            reader.consume(found.length);

            return found.symbol;
        }

    private:
        // The symbol of a code too long for the table, from the next m_longest bits: tries each longer length, one
        // bit at a time, until the code is one of that length's.
        [[nodiscard]] std::uint16_t decode_long(BitReader& reader, const std::uint32_t bits) const
        {
            std::uint32_t code = reverse_bits(bits, m_table_bits);

            for (int length = m_table_bits + 1; length <= m_longest; ++length)
            {
                code = code << 1 | (bits >> (length - 1) & 1);

                const group& same_length = m_groups[length];

                if (code >= same_length.first_code && code - same_length.first_code < same_length.count)
                {
                    reader.consume(length);

                    return m_symbols[same_length.first_place + code - same_length.first_code];
                }
            }

            throw std::runtime_error("The compressed data has a Huffman code that isn't in its table");
        }

        struct entry
        {
            std::uint16_t symbol { };

            // 0 for bit patterns that aren't a code.
            std::uint8_t length { };
        };

        // The codes of one length, which follow on from each other.
        struct group
        {
            std::uint32_t first_code { };
            std::uint32_t count      { };

            // Where their symbols start in m_symbols.
            std::uint32_t first_place { };
        };

        std::vector<entry> m_table;
        int                m_table_bits { };
        int                m_longest    { };

        // By code length, and the symbols in the order of their codes.
        std::array<group, MAXIMUM_CODE_LENGTH + 1> m_groups { };
        std::vector<std::uint16_t>                 m_symbols;
    };

    // Decompresses DEFLATE blocks one after another until the last one.
    class Inflater
    {
    public:
        // Room for reserved_size bytes is made at the start. More is made as the data needs it, up to
        // maximum_size.
        Inflater(BitReader& reader, const std::size_t reserved_size, const std::size_t maximum_size)
            : m_reader(reader)
            , m_maximum_size(maximum_size)
        {
            m_output.reserve(reserved_size);
        }

        [[nodiscard]] std::vector<std::byte> inflate()
        {
            bool last_block = false;

            while (!last_block)
            {
                last_block = m_reader.read_bits(1) == 1;

                switch (m_reader.read_bits(2))
                {
                    case 0:  read_stored_block();  break;
                    case 1:  read_fixed_block();   break;
                    case 2:  read_dynamic_block(); break;
                    default: throw std::runtime_error("The compressed data has a block of an unknown type");
                }
            }

            return std::move(m_output);
        }

    private:
        // Bytes kept as they are, after their length and the length's complement.
        void read_stored_block()
        {
            m_reader.align_to_byte();

            const std::uint32_t length     = m_reader.read_bits(16);
            const std::uint32_t complement = m_reader.read_bits(16);

            if ((length ^ 0xFFFF) != complement)
            {
                throw std::runtime_error("A stored block's length doesn't match its check");
            }

            make_room(length);
            m_reader.copy_bytes(m_output, length);
        }

        // Coded with the Huffman codes the DEFLATE standard fixes.
        void read_fixed_block()
        {
            // Built once, the first time a fixed block is read, as they never change.
            static const HuffmanDecoder literals { FIXED_LITERAL_LENGTHS };
            static const HuffmanDecoder distances { FIXED_DISTANCE_LENGTHS };

            read_symbols(literals, distances);
        }

        // Coded with Huffman codes sent at the start of the block, themselves coded with a third Huffman code.
        void read_dynamic_block()
        {
            const std::size_t literal_count     = m_reader.read_bits(5) + 257;
            const std::size_t distance_count    = m_reader.read_bits(5) + 1;
            const std::size_t code_length_count = m_reader.read_bits(4) + 4;

            std::array<std::uint8_t, 19> code_length_lengths { };

            for (std::size_t index = 0; index < code_length_count; ++index)
            {
                code_length_lengths[CODE_LENGTH_ORDER[index]] = static_cast<std::uint8_t>(m_reader.read_bits(3));
            }

            const HuffmanDecoder code_length_decoder { code_length_lengths };

            // The literal and distance code lengths run on as one list, so a repeat can cross from one to the
            // other.
            std::vector<std::uint8_t> lengths;

            while (lengths.size() < literal_count + distance_count)
            {
                const std::uint16_t symbol = code_length_decoder.decode(m_reader);

                if (symbol < 16)
                {
                    lengths.push_back(static_cast<std::uint8_t>(symbol));
                    continue;
                }

                // 16 repeats the last length 3 to 6 times, 17 gives 3 to 10 zeros and 18 gives 11 to 138.
                std::uint8_t repeated { };
                std::size_t  count    { };

                if (symbol == 16)
                {
                    if (lengths.empty())
                    {
                        throw std::runtime_error("A dynamic block repeats a code length before the first one");
                    }

                    repeated = lengths.back();
                    count    = 3 + m_reader.read_bits(2);
                }
                else if (symbol == 17)
                {
                    count = 3 + m_reader.read_bits(3);
                }
                else
                {
                    count = 11 + m_reader.read_bits(7);
                }

                lengths.insert(lengths.end(), count, repeated);
            }

            if (lengths.size() > literal_count + distance_count)
            {
                throw std::runtime_error("A dynamic block's code lengths run past the end");
            }

            if (lengths[END_OF_BLOCK] == 0)
            {
                throw std::runtime_error("A dynamic block has no code for its end");
            }

            const std::span<const std::uint8_t> all { lengths };

            read_symbols(HuffmanDecoder { all.first(literal_count) }, HuffmanDecoder { all.subspan(literal_count) });
        }

        // Literal bytes, and lengths and distances that copy bytes already decompressed, up to the block's end.
        void read_symbols(const HuffmanDecoder& literals, const HuffmanDecoder& distances)
        {
            while (true)
            {
                const std::uint16_t symbol = literals.decode(m_reader);

                if (symbol < END_OF_BLOCK)
                {
                    make_room(1);
                    m_output.push_back(static_cast<std::byte>(symbol));
                    continue;
                }

                if (symbol == END_OF_BLOCK)
                {
                    return;
                }

                const std::size_t length_index = symbol - 257u;

                if (length_index >= LENGTH_BASES.size())
                {
                    throw std::runtime_error(std::format("The compressed data has the length symbol {}", symbol));
                }

                const std::size_t length         = LENGTH_BASES[length_index] + m_reader.read_bits(LENGTH_EXTRA_BITS[length_index]);
                const std::size_t distance_index = distances.decode(m_reader);

                if (distance_index >= DISTANCE_BASES.size())
                {
                    throw std::runtime_error(std::format("The compressed data has the distance symbol {}", distance_index));
                }

                const std::size_t distance = DISTANCE_BASES[distance_index] + m_reader.read_bits(DISTANCE_EXTRA_BITS[distance_index]);

                if (distance > m_output.size())
                {
                    throw std::runtime_error(std::format("The compressed data copies from {} bytes back, but only {} came before", distance, m_output.size()));
                }

                make_room(length);

                // One byte at a time, since a copy may run into the bytes it is making, which repeats them.
                const std::size_t start = m_output.size() - distance;

                for (std::size_t index = 0; index < length; ++index)
                {
                    m_output.push_back(m_output[start + index]);
                }
            }
        }

        // Throws if this many more bytes would take the output past its maximum size.
        void make_room(const std::size_t bytes) const
        {
            if (bytes > m_maximum_size - m_output.size())
            {
                throw std::runtime_error(std::format("The compressed data decompresses to more than {} bytes", m_maximum_size));
            }
        }

        BitReader&             m_reader;
        std::size_t            m_maximum_size { };
        std::vector<std::byte> m_output;
    };

    // Writes bits from the lowest bit of each byte up, as DEFLATE stores them.
    class BitWriter
    {
    public:
        // The lowest count bits of value, lowest first.
        void write_bits(const std::uint32_t value, const int count)
        {
            m_buffer   |= std::uint64_t { value } << m_buffered;
            m_buffered += count;

            while (m_buffered >= 8)
            {
                m_bytes.push_back(static_cast<std::byte>(m_buffer & 0xFF));
                m_buffer  >>= 8;
                m_buffered -= 8;
            }
        }

        // A Huffman code, which is stored highest bit first.
        void write_code(const std::uint32_t code, const int length)
        {
            write_bits(reverse_bits(code, length), length);
        }

        // Fills the last byte with zeros.
        void align_to_byte()
        {
            if (m_buffered > 0)
            {
                write_bits(0, 8 - m_buffered);
            }
        }

        void write_byte(const std::uint8_t value)
        {
            write_bits(value, 8);
        }

        // Whole bytes. Only once aligned to a byte, as they go straight after the bytes written so far.
        void write_bytes(const std::span<const std::byte> bytes)
        {
            m_bytes.insert(m_bytes.end(), bytes.begin(), bytes.end());
        }

        [[nodiscard]] std::vector<std::byte> take_bytes()
        {
            return std::move(m_bytes);
        }

    private:
        std::vector<std::byte> m_bytes;
        std::uint64_t          m_buffer   { };
        int                    m_buffered { };
    };

    // Compresses data into one DEFLATE block with the fixed Huffman codes, replacing each run of bytes that
    // appeared before with how long it is and how far back.
    class Deflater
    {
    public:
        Deflater(const std::span<const std::byte> data, BitWriter& writer)
            : m_data(data)
            , m_writer(writer)
            , m_heads(HASH_SIZE, NO_POSITION)
            , m_previous(WINDOW_SIZE, NO_POSITION)
        {
        }

        void deflate()
        {
            // The only and last block, with the fixed codes.
            m_writer.write_bits(1, 1);
            m_writer.write_bits(1, 2);

            std::size_t position = 0;

            while (position < m_data.size())
            {
                const auto [length, distance] = longest_match(position);

                if (length >= MINIMUM_MATCH)
                {
                    write_match(length, distance);

                    for (std::size_t index = 0; index < length; ++index)
                    {
                        remember(position + index);
                    }

                    position += length;
                }
                else
                {
                    write_literal(std::to_integer<std::uint16_t>(m_data[position]));
                    remember(position);
                    position += 1;
                }
            }

            write_literal(END_OF_BLOCK);
        }

    private:
        struct match
        {
            std::size_t length   { };
            std::size_t distance { };
        };

        static constexpr std::size_t NO_POSITION = std::numeric_limits<std::size_t>::max();

        // Which list of earlier places the 3 bytes at position belong to.
        [[nodiscard]] std::size_t hash(const std::size_t position) const
        {
            const auto first  = std::to_integer<std::size_t>(m_data[position]);
            const auto second = std::to_integer<std::size_t>(m_data[position + 1]);
            const auto third  = std::to_integer<std::size_t>(m_data[position + 2]);

            return (first << 10 ^ second << 5 ^ third) & (HASH_SIZE - 1);
        }

        // Adds position to the front of the list for its 3 bytes, so later matches can find it.
        void remember(const std::size_t position)
        {
            if (position + MINIMUM_MATCH > m_data.size())
            {
                return;
            }

            const std::size_t bucket = hash(position);

            m_previous[position % WINDOW_SIZE] = m_heads[bucket];
            m_heads[bucket]                    = position;
        }

        // The longest earlier run within the window that matches the bytes at position, trying the nearest
        // places with the same first 3 bytes first.
        [[nodiscard]] match longest_match(const std::size_t position) const
        {
            match best;

            if (position + MINIMUM_MATCH > m_data.size())
            {
                return best;
            }

            const std::size_t longest_possible = std::min(MAXIMUM_MATCH, m_data.size() - position);

            std::size_t candidate = m_heads[hash(position)];

            for (int tries = 0; tries < MAXIMUM_CHAIN && candidate != NO_POSITION && position - candidate <= WINDOW_SIZE; ++tries)
            {
                // Checking the byte that would make it longer than the best first skips most candidates quickly.
                if (m_data[candidate + best.length] == m_data[position + best.length])
                {
                    std::size_t length = 0;

                    while (length < longest_possible && m_data[candidate + length] == m_data[position + length])
                    {
                        ++length;
                    }

                    if (length > best.length)
                    {
                        best = { .length = length, .distance = position - candidate };

                        if (length == longest_possible)
                        {
                            break;
                        }
                    }
                }

                const std::size_t next = m_previous[candidate % WINDOW_SIZE];

                // Places more than a window back have been overwritten by newer ones, which would go forward.
                if (next == NO_POSITION || next >= candidate)
                {
                    break;
                }

                candidate = next;
            }

            return best;
        }

        // The fixed code for a literal byte, the end of the block or a length symbol.
        void write_literal(const std::uint16_t symbol)
        {
            if (symbol < 144)
            {
                m_writer.write_code(0x30 + symbol, 8);
            }
            else if (symbol < 256)
            {
                m_writer.write_code(0x190 + (symbol - 144u), 9);
            }
            else if (symbol < 280)
            {
                m_writer.write_code(symbol - 256u, 7);
            }
            else
            {
                m_writer.write_code(0xC0 + (symbol - 280u), 8);
            }
        }

        void write_match(const std::size_t length, const std::size_t distance)
        {
            // The last base at or below the value, and the rest in the extra bits.
            std::size_t length_index = LENGTH_BASES.size() - 1;

            while (LENGTH_BASES[length_index] > length)
            {
                --length_index;
            }

            std::size_t distance_index = DISTANCE_BASES.size() - 1;

            while (DISTANCE_BASES[distance_index] > distance)
            {
                --distance_index;
            }

            write_literal(static_cast<std::uint16_t>(257 + length_index));
            m_writer.write_bits(static_cast<std::uint32_t>(length - LENGTH_BASES[length_index]), LENGTH_EXTRA_BITS[length_index]);

            // Distance codes are all 5 bits in a fixed block.
            m_writer.write_code(static_cast<std::uint32_t>(distance_index), 5);
            m_writer.write_bits(static_cast<std::uint32_t>(distance - DISTANCE_BASES[distance_index]), DISTANCE_EXTRA_BITS[distance_index]);
        }

        std::span<const std::byte> m_data;
        BitWriter&                 m_writer;

        // The newest position for each hash, and for each position in the window the one before it with the
        // same hash.
        std::vector<std::size_t> m_heads;
        std::vector<std::size_t> m_previous;
    };

    // Writes data as it is, in DEFLATE's stored blocks, the last one marked as such.
    class StoredBlocks
    {
    public:
        StoredBlocks(const std::span<const std::byte> data, BitWriter& writer)
            : m_data(data)
            , m_writer(writer)
        {
        }

        // How many bytes stored blocks take for this many bytes of data, starting on a byte. Empty data still
        // takes one block.
        [[nodiscard]] static std::size_t size(const std::size_t data_size)
        {
            const std::size_t blocks = std::max<std::size_t>(1, (data_size + LARGEST_STORED_BLOCK - 1) / LARGEST_STORED_BLOCK);

            // Each block's 3 header bits take a byte of their own, as the length starts on the next byte.
            return data_size + blocks * (1 + STORED_BLOCK_HEADER);
        }

        void write()
        {
            std::size_t position = 0;

            do
            {
                const std::size_t length = std::min(LARGEST_STORED_BLOCK, m_data.size() - position);
                const bool        last   = position + length == m_data.size();

                m_writer.write_bits(last ? 1 : 0, 1);
                m_writer.write_bits(0, 2);
                m_writer.align_to_byte();

                m_writer.write_bits(static_cast<std::uint32_t>(length), 16);
                m_writer.write_bits(static_cast<std::uint32_t>(length ^ 0xFFFF), 16);
                m_writer.write_bytes(m_data.subspan(position, length));

                position += length;
            }
            while (position < m_data.size());
        }

    private:
        std::span<const std::byte> m_data;
        BitWriter&                 m_writer;
    };
}

std::vector<std::byte> Zlib::compress(const std::span<const std::byte> data)
{
    BitWriter writer;

    writer.write_byte(HEADER_METHOD);
    writer.write_byte(HEADER_FLAGS);

    // DEFLATE starts on a byte, after the header, so it can be written apart and then added whole.
    BitWriter fixed;
    Deflater { data, fixed }.deflate();
    fixed.align_to_byte();

    const std::vector<std::byte> deflated = fixed.take_bytes();

    // Data with few repeats, such as noise, comes out larger with the fixed codes, up to 9 bits a byte, so it is
    // stored as it is instead when that is smaller.
    if (deflated.size() <= StoredBlocks::size(data.size()))
    {
        writer.write_bytes(deflated);
    }
    else
    {
        StoredBlocks { data, writer }.write();
    }

    // The checksum, highest byte first.
    const std::uint32_t checksum = adler32(data);

    for (int shift = 24; shift >= 0; shift -= 8)
    {
        writer.write_byte(static_cast<std::uint8_t>(checksum >> shift));
    }

    return writer.take_bytes();
}

std::vector<std::byte> Zlib::decompress(const std::span<const std::byte> data, const std::size_t expected_size, const std::size_t maximum_size)
{
    BitReader reader { data };

    const std::uint32_t method = reader.read_bits(8);
    const std::uint32_t flags  = reader.read_bits(8);

    // The two header bytes, read as one number highest byte first, are a multiple of 31.
    if ((method << 8 | flags) % 31 != 0)
    {
        throw std::runtime_error("The zlib header is damaged");
    }

    if ((method & 0x0F) != DEFLATE_METHOD || (method >> 4) > LARGEST_WINDOW_LOG)
    {
        throw std::runtime_error("The zlib data isn't compressed with DEFLATE");
    }

    // A preset dictionary, which PNG never uses.
    if (flags & 0x20)
    {
        throw std::runtime_error("The zlib data needs a preset dictionary");
    }

    // Room for what the data should decompress to, but no more than its bytes can give, so a small file that
    // claims to hold a huge image doesn't take the memory for it before its data is read.
    const std::size_t longest_output = data.size() > maximum_size / LARGEST_EXPANSION ? maximum_size : data.size() * LARGEST_EXPANSION;

    std::vector<std::byte> output = Inflater { reader, std::min({ expected_size, maximum_size, longest_output }), maximum_size }.inflate();

    reader.align_to_byte();

    std::uint32_t checksum = 0;

    for (int byte = 0; byte < 4; ++byte)
    {
        checksum = checksum << 8 | reader.read_bits(8);
    }

    if (checksum != adler32(output))
    {
        throw std::runtime_error("The decompressed data doesn't match its checksum");
    }

    return output;
}
