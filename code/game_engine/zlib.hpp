#pragma once

// The zlib format (RFC 1950) around DEFLATE compressed data (RFC 1951), as PNG files store their pixels.
class Zlib
{
public:
    // Only static functions: there is nothing to create.
    Zlib() = delete;

    // Compresses data by finding repeated runs of bytes (LZ77) and coding them with DEFLATE's fixed Huffman
    // codes, or stores it as it is when that would be smaller, so the result is never more than a few bytes
    // larger than the data.
    [[nodiscard]] static std::vector<std::byte> compress(std::span<const std::byte> data);

    // Decompresses any zlib data: stored, fixed Huffman and dynamic Huffman blocks. Throws if the data is
    // damaged, including when its checksum doesn't match. expected_size is how many bytes the data should
    // decompress to, so room for them is made once, as long as the data is long enough to hold them: 0 when it
    // isn't known. A wrong guess only costs time. It
    // throws as soon as the data decompresses to more than maximum_size bytes, so a small file can't fill the
    // memory with a run repeated millions of times.
    [[nodiscard]] static std::vector<std::byte> decompress(std::span<const std::byte> data, std::size_t expected_size, std::size_t maximum_size);
};
