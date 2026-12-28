#pragma once

// Reads the packets of an Ogg file, the container OGG Vorbis music comes in. An Ogg file is a run of pages of
// up to 255 segments each, and packets are made of segments, so one packet can span pages. Only the first logical
// stream is read, which is the only one in a music file. Page checksums aren't checked.
class OggReader
{
public:
    struct packet
    {
        std::vector<std::byte> bytes;

        // The granule position of the page this packet ends on, if it is the last packet that ends there: for
        // Vorbis, how many samples per channel the stream holds up to the end of this packet.
        std::optional<std::int64_t> granule;

        // Whether it is the stream's last packet.
        bool last { };
    };

    // The file's bytes, which must outlive the reader. Throws if they don't start with an Ogg page.
    explicit OggReader(std::span<const std::byte> data);

    // The next packet, or nothing at the end of the stream.
    [[nodiscard]] std::optional<packet> next();

    // Goes back to the first packet.
    void rewind();

private:
    // Reads the page at m_next_page. Returns false at the end of the data, or at a damaged page.
    bool read_page();

    std::span<const std::byte> m_data;

    std::size_t m_next_page { };

    // The page being read: its segment sizes, where its data starts, and how far into both the reading is.
    std::vector<std::uint8_t> m_segments;
    std::size_t               m_segment       { };
    std::size_t               m_data_offset   { };
    std::int64_t              m_page_granule  { };
    bool                      m_page_last     { };
    bool                      m_has_page      { };

    // Just past the segment that ends the page's last packet, which the page's granule and last flag are for.
    std::size_t m_last_packet_end { };

    // The stream being read, by its serial number, set by the first page.
    std::optional<std::uint32_t> m_serial;
};
