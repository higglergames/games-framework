#include "binary_file.hpp"

#include "core/file.hpp"

BinaryFile::BinaryFile(const std::filesystem::path& path)
    : m_path(path)
    , m_content(core::File::read<std::vector<std::byte>>(path))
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
