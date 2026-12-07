#pragma once

// The zlib format (RFC 1950) around DEFLATE compressed data (RFC 1951), as PNG files store their pixels.
class Zlib
{
public:
    // Only static functions: there is nothing to create.
    Zlib() = delete;

    // Compresses data by finding repeated runs of bytes (LZ77) and coding them with DEFLATE's fixed Huffman
    // codes.
    [[nodiscard]] static std::vector<std::byte> compress(std::span<const std::byte> data);

    // Decompresses any zlib data: stored, fixed Huffman and dynamic Huffman blocks. Throws if the data is
    // damaged, including when its checksum doesn't match.
    [[nodiscard]] static std::vector<std::byte> decompress(std::span<const std::byte> data);
};
