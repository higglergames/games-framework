#include "big_endian_reader.hpp"

BigEndianReader::BigEndianReader(const std::span<const std::byte> data)
    : m_data(data)
{
}

void BigEndianReader::seek(const std::size_t offset)
{
    if (offset > m_data.size())
    {
        throw std::runtime_error(std::format("Offset {} is past the end of {} bytes", offset, m_data.size()));
    }

    m_position = offset;
}

void BigEndianReader::skip(const std::size_t count)
{
    require(count);
    m_position += count;
}

std::size_t BigEndianReader::position() const
{
    return m_position;
}

std::size_t BigEndianReader::size() const
{
    return m_data.size();
}

std::uint8_t BigEndianReader::read_uint8()
{
    require(1);
    return std::to_integer<std::uint8_t>(m_data[m_position++]);
}

std::int8_t BigEndianReader::read_int8()
{
    return static_cast<std::int8_t>(read_uint8());
}

std::uint16_t BigEndianReader::read_uint16()
{
    const std::uint16_t high = read_uint8();
    const std::uint16_t low  = read_uint8();

    return static_cast<std::uint16_t>(high << 8 | low);
}

std::int16_t BigEndianReader::read_int16()
{
    return static_cast<std::int16_t>(read_uint16());
}

std::uint32_t BigEndianReader::read_uint32()
{
    const std::uint32_t high = read_uint16();
    const std::uint32_t low  = read_uint16();

    return high << 16 | low;
}

float BigEndianReader::read_f2dot14()
{
    // 1 << 14 is 1.0.
    return static_cast<float>(read_int16()) / 16384.0f;
}

BigEndianReader BigEndianReader::part(const std::size_t offset, const std::size_t length) const
{
    if (offset > m_data.size() || length > m_data.size() - offset)
    {
        throw std::runtime_error(std::format("Bytes {} to {} are past the end of {} bytes", offset, offset + length, m_data.size()));
    }

    return BigEndianReader { m_data.subspan(offset, length) };
}

void BigEndianReader::require(const std::size_t count) const
{
    if (count > m_data.size() - m_position)
    {
        throw std::runtime_error(std::format("Needs {} more bytes at offset {}, but the data ends at {}", count, m_position, m_data.size()));
    }
}
