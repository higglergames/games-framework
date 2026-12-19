#pragma once

// A 64-bit number made from data (FNV-1a), which almost always changes when the data does. It tells whether a
// cache file was made from the files it was made from, without keeping copies of them. Not for security: data
// can be made to match on purpose.
class Fingerprint
{
public:
    // Adds the bytes, in order: the same bytes added in a different order give a different fingerprint.
    void add(std::span<const std::byte> data);

    // Adds the text's bytes and then its length, so "ab" and "c" don't match "a" and "bc".
    void add(std::string_view text);

    // Adds the number's bytes, such as a setting the data was made with, so changing it changes the fingerprint.
    template <typename Number>
        requires std::is_arithmetic_v<Number>
    void add(const Number number)
    {
        add(std::as_bytes(std::span { &number, 1 }));
    }

    // As 16 hexadecimal digits, such as "9ad0c4b3e5f16a72".
    [[nodiscard]] std::string to_string() const;

private:
    static constexpr std::uint64_t OFFSET_BASIS = 0xCBF29CE484222325;
    static constexpr std::uint64_t PRIME        = 0x100000001B3;

    std::uint64_t m_hash { OFFSET_BASIS };
};
