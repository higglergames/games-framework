#pragma once

// The full content of a file as bytes, read when the object is created. Throws if the file cannot be read.
class BinaryFile
{
public:
    // TODO transform this into a static class with a single read/load method (and write later)?
    explicit BinaryFile(const std::filesystem::path& path);

    [[nodiscard]] const std::filesystem::path& path() const;
    [[nodiscard]] std::span<const std::byte>   content() const;

private:
    std::filesystem::path  m_path;
    std::vector<std::byte> m_content;
};
