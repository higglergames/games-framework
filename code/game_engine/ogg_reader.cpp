#include "ogg_reader.hpp"

namespace
{
    // A page's fixed header, before its segment table.
    constexpr std::size_t PAGE_HEADER_SIZE = 27;

    // Header type flags.
    constexpr std::uint8_t LAST_PAGE = 0x04;

    // A segment this long continues on into the next one.
    constexpr std::uint8_t CONTINUED_SEGMENT = 255;

    template <typename T>
    T read_little_endian(const std::span<const std::byte> data, const std::size_t offset)
    {
        T value { };

        for (std::size_t index = 0; index < sizeof(T); ++index)
        {
            value |= static_cast<T>(std::to_integer<std::uint8_t>(data[offset + index])) << (8 * index);
        }

        return value;
    }

    bool starts_page(const std::span<const std::byte> data, const std::size_t offset)
    {
        return offset + 4 <= data.size() && data[offset] == std::byte { 'O' } && data[offset + 1] == std::byte { 'g' } && data[offset + 2] == std::byte { 'g' } && data[offset + 3] == std::byte { 'S' };
    }
}

OggReader::OggReader(const std::span<const std::byte> data)
    : m_data(data)
{
    if (!starts_page(data, 0))
    {
        throw std::runtime_error("This isn't an Ogg file");
    }
}

std::optional<OggReader::packet> OggReader::next()
{
    packet result { };

    while (true)
    {
        if (!m_has_page || m_segment == m_segments.size())
        {
            if (!read_page())
            {
                // A packet cut off by the end of the file isn't whole, so it isn't given.
                return std::nullopt;
            }

            continue;
        }

        const std::uint8_t size = m_segments[m_segment++];

        const auto begin = m_data.begin() + static_cast<std::ptrdiff_t>(m_data_offset);

        result.bytes.insert(result.bytes.end(), begin, begin + size);
        m_data_offset += size;

        if (size < CONTINUED_SEGMENT)
        {
            // The granule is the last packet's that ends on the page, which isn't the page's last segment when
            // the next packet starts on this page and goes on into the next.
            if (m_segment == m_last_packet_end)
            {
                result.granule = m_page_granule;
                result.last    = m_page_last;
            }

            return result;
        }
    }
}

void OggReader::rewind()
{
    m_next_page = 0;
    m_has_page  = false;
    m_segments.clear();
    m_segment = 0;
}

bool OggReader::read_page()
{
    while (true)
    {
        if (!starts_page(m_data, m_next_page) || m_next_page + PAGE_HEADER_SIZE > m_data.size())
        {
            m_has_page = false;
            return false;
        }

        const std::size_t   page          = m_next_page;
        const std::uint8_t  header_type   = std::to_integer<std::uint8_t>(m_data[page + 5]);
        const auto          granule       = read_little_endian<std::int64_t>(m_data, page + 6);
        const auto          serial        = read_little_endian<std::uint32_t>(m_data, page + 14);
        const std::size_t   segment_count = std::to_integer<std::uint8_t>(m_data[page + 26]);

        if (page + PAGE_HEADER_SIZE + segment_count > m_data.size())
        {
            m_has_page = false;
            return false;
        }

        std::size_t data_size = 0;
        std::vector<std::uint8_t> segments(segment_count);

        for (std::size_t index = 0; index < segment_count; ++index)
        {
            segments[index] = std::to_integer<std::uint8_t>(m_data[page + PAGE_HEADER_SIZE + index]);
            data_size      += segments[index];
        }

        const std::size_t data_offset = page + PAGE_HEADER_SIZE + segment_count;

        if (data_offset + data_size > m_data.size())
        {
            m_has_page = false;
            return false;
        }

        m_next_page = data_offset + data_size;

        if (!m_serial)
        {
            m_serial = serial;
        }

        // Pages of other streams, such as a video's, are skipped.
        if (serial != *m_serial)
        {
            continue;
        }

        // Past the last segment that ends a packet, or 0 if none does, as on a page in the middle of a long one.
        const auto last_end = std::ranges::find_if(segments.rbegin(), segments.rend(), [](const std::uint8_t size) { return size < CONTINUED_SEGMENT; });

        m_last_packet_end = static_cast<std::size_t>(segments.rend() - last_end);

        m_segments     = std::move(segments);
        m_segment      = 0;
        m_data_offset  = data_offset;
        m_page_granule = granule;
        m_page_last    = (header_type & LAST_PAGE) != 0;
        m_has_page     = true;

        return true;
    }
}
