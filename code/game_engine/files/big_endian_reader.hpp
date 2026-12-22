#pragma once

// Reads numbers stored with their most significant byte first, as TrueType fonts store them, moving forward
// through a block of bytes. Throws when a read would go past the end, so damaged data can't be read outside of
// its block.
class BigEndianReader
{
public:
    explicit BigEndianReader(std::span<const std::byte> data);

    // Moves to offset, counted from the start of the block.
    void seek(std::size_t offset);
    void skip(std::size_t count);

    [[nodiscard]] std::size_t position() const;

    // How many bytes the block has.
    [[nodiscard]] std::size_t size() const;

    [[nodiscard]] std::uint8_t  read_uint8();
    [[nodiscard]] std::int8_t   read_int8();
    [[nodiscard]] std::uint16_t read_uint16();
    [[nodiscard]] std::int16_t  read_int16();
    [[nodiscard]] std::uint32_t read_uint32();

    // A 2.14 fixed point number, as glyph transforms use: a signed 16-bit number with 14 bits after the point.
    [[nodiscard]] float read_f2dot14();

    // The length bytes from offset as a block of their own, read from its start.
    [[nodiscard]] BigEndianReader part(std::size_t offset, std::size_t length) const;

private:
    // Throws if fewer than count bytes are left.
    void require(std::size_t count) const;

    std::span<const std::byte> m_data;
    std::size_t                m_position { };
};
