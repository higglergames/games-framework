#pragma once

#include "ogg_reader.hpp"

// Decodes OGG Vorbis audio, as the Vorbis I specification describes and libvorbis and most tools write it, a
// packet at a time, so music can be played while it is decoded rather than held whole in memory. Floor type 0,
// which no encoder has used since 2002, isn't supported.
class VorbisDecoder
{
public:
    // The file's bytes, which the decoder keeps a share of. Reads the three header packets. Throws if they aren't
    // Vorbis, or use what isn't supported, such as more than 8 channels.
    explicit VorbisDecoder(std::shared_ptr<const std::vector<std::byte>> file);

    [[nodiscard]] int channels() const;

    // Samples per second, per channel.
    [[nodiscard]] int sample_rate() const;

    // Decodes the next packet, adding its samples to the end of samples, one frame of all the channels after
    // another. They are meant to be from -1 to 1, but can pass it, as Vorbis doesn't keep the sound exactly, and
    // a damaged file's can by far. They are always finite. Returns how many frames it added, which can be 0, or
    // nothing at the end of the stream. The first call decodes the whole first audio page, to leave out the
    // samples before the stream's start, as its granule gives it, the way libvorbisfile does. A damaged packet
    // doesn't fail. One that isn't audio, or names a mode the file lacks, is skipped: it adds nothing, and the
    // next packet joins the one before it. One cut short is decoded as far as it goes, as the specification asks:
    // a channel whose floor is cut off is silent for that packet, and the residue past the end is zero.
    [[nodiscard]] std::optional<std::size_t> decode(std::vector<float>& samples);

    // Goes back to the start of the audio, as if just made.
    void restart();

private:
    // Reads bits from the least significant one of each byte up, as Vorbis packs them.
    class BitReader
    {
    public:
        explicit BitReader(std::span<const std::byte> bytes);

        // Reads up to 32 bits. Past the end it gives 0 and remembers that it ran out.
        [[nodiscard]] std::uint32_t read(int bits);

        [[nodiscard]] bool ran_out() const;

        // How many bits are left to read.
        [[nodiscard]] std::size_t bits_left() const;

    private:
        std::span<const std::byte> m_bytes;
        std::size_t                m_bit     { };
        bool                       m_ran_out { };
    };

    struct codebook
    {
        int dimensions { };
        int entries    { };

        // A binary tree of the codewords: each node's two children are another node's index, more than 0, an
        // entry as -(entry + 1), or 0 when there is no codeword that way.
        std::vector<std::array<std::int32_t, 2>> tree;

        // Each entry's vector of dimensions values, when the codebook has them.
        std::vector<float> values;
    };

    // How the setup header says to decode each part of an audio packet. Named for that, so floor_setup doesn't hide
    // std::floor in the class, and a local can be called floor.
    struct floor_setup
    {
        std::vector<int> partition_classes;

        std::vector<int>                class_dimensions;
        std::vector<int>                class_subclasses;
        std::vector<int>                class_masterbooks;
        std::vector<std::array<int, 8>> subclass_books;

        int multiplier { };

        // The x of each point of the curve, in the order they are coded, and that order sorted by x.
        std::vector<int>         x;
        std::vector<std::size_t> sorted;

        // The points either side of each, among those before it, which predict it.
        std::vector<std::size_t> low_neighbour;
        std::vector<std::size_t> high_neighbour;
    };

    struct residue_setup
    {
        int type { };

        std::size_t begin          { };
        std::size_t end            { };
        std::size_t partition_size { };

        int classifications { };
        int classbook       { };

        // For each classification, a codebook for each of the 8 passes, or -1.
        std::vector<std::array<int, 8>> books;
    };

    struct mapping_setup
    {
        // Pairs of channels coded as a magnitude and an angle.
        std::vector<std::pair<int, int>> coupling;

        // Which submap each channel uses, and each submap's floor and residue.
        std::vector<int> channel_submaps;
        std::vector<int> submap_floors;
        std::vector<int> submap_residues;
    };

    struct mode_setup
    {
        bool long_block { };
        int  mapping    { };
    };

    // The fast inverse MDCT of one block size, with its twiddle factors worked out once.
    struct transform
    {
        std::size_t size { };

        std::vector<std::complex<float>> pre_twiddle;
        std::vector<std::complex<float>> post_twiddle;
        std::vector<std::complex<float>> roots;
        std::vector<std::size_t>         bit_reversed;
    };

    void read_identification(std::span<const std::byte> packet);
    void read_comment(std::span<const std::byte> packet);
    void read_setup(std::span<const std::byte> packet);

    // Whether the next six bytes are "vorbis", which each header has after its packet type.
    [[nodiscard]] static bool read_signature(BitReader& reader);

    // Throws if the codebook has more entries than entries_left, which the codebooks before it left of their budget.
    [[nodiscard]] codebook      read_codebook(BitReader& reader, std::size_t entries_left) const;
    [[nodiscard]] floor_setup   read_floor(BitReader& reader) const;
    [[nodiscard]] residue_setup read_residue(BitReader& reader) const;
    [[nodiscard]] mapping_setup read_mapping(BitReader& reader) const;

    // decode() for the packets of the first audio page, which places the stream's start.
    [[nodiscard]] std::optional<std::size_t> decode_first_page(std::vector<float>& samples);

    // Decodes a packet and adds the frames it completes to samples, as decode() describes. Returns how many.
    [[nodiscard]] std::size_t decode_packet(const OggReader::packet& packet, std::vector<float>& samples);

    // Decodes an audio packet into m_current, windowed. Returns its block size, or 0 if it can't be decoded.
    [[nodiscard]] std::size_t decode_block(std::span<const std::byte> packet);

    // The entry of the next codeword, or -1 if the packet ran out or the bits match no codeword.
    [[nodiscard]] static int decode_entry(BitReader& reader, const codebook& book);

    // Reads a channel's floor curve points. False if the channel has nothing this packet.
    [[nodiscard]] bool read_floor_points(BitReader& reader, const floor_setup& floor, std::vector<int>& points) const;

    // Turns the points into the floor curve over half a block, as amplitudes.
    void synthesize_floor(const floor_setup& floor, const std::vector<int>& points, std::span<float> curve) const;

    // Reads a submap's residue into its channels' spectra, leaving out the channels to skip.
    void read_residue_vectors(BitReader& reader, const residue_setup& residue, std::span<std::vector<float>* const> vectors, const std::vector<bool>& skip, std::size_t half) const;

    void inverse_mdct(const transform& transform, std::span<const float> coefficients, std::span<float> output) const;

    [[nodiscard]] static transform make_transform(std::size_t size);

    std::shared_ptr<const std::vector<std::byte>> m_file;
    OggReader                                     m_reader;

    int m_channels    { };
    int m_sample_rate { };

    std::array<std::size_t, 2> m_block_sizes { };

    std::vector<codebook>      m_codebooks;
    std::vector<floor_setup>   m_floors;
    std::vector<residue_setup> m_residues;
    std::vector<mapping_setup> m_mappings;
    std::vector<mode_setup>    m_modes;

    std::array<transform, 2> m_transforms;

    // The rising half of the window for a short and a long block's overlap.
    std::array<std::vector<float>, 2> m_slopes;

    // The block just decoded and the one before it, windowed, per channel, and the one before's size, 0 before
    // the first block.
    std::vector<std::vector<float>> m_current;
    std::vector<std::vector<float>> m_previous;
    std::size_t                     m_previous_size { };

    // The stream's position after the frames given so far, in the granule's terms, to cut the last packet at the
    // stream's end, and whether the start has been placed yet.
    std::int64_t m_position     { };
    bool         m_start_placed { };
};
