#include "binary_file.hpp"

#include "file_reader.hpp"

BinaryFile::BinaryFile(const std::filesystem::path& path)
    : m_path(path)
    , m_content(FileReader::read<std::vector<std::byte>>(path))
{
}

const std::filesystem::path& BinaryFile::path() const
{
    return m_path;
}

std::span<const std::byte> BinaryFile::content() const
{
    return m_content;
}
