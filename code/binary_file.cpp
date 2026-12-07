#include "binary_file.hpp"

BinaryFile::BinaryFile(const std::filesystem::path& path)
    : m_path(path)
{
    std::ifstream file { path, std::ios::binary };

    if (!file)
    {
        throw std::runtime_error(std::format("Failed to open file '{}'", path.string()));
    }

    const std::vector<char> characters { std::istreambuf_iterator<char> { file }, std::istreambuf_iterator<char> { } };

    if (file.bad())
    {
        throw std::runtime_error(std::format("Failed to read file '{}'", path.string()));
    }

    m_content.resize(characters.size());
    std::ranges::transform(characters, m_content.begin(), [](const char character) { return static_cast<std::byte>(character); });
}

const std::filesystem::path& BinaryFile::path() const
{
    return m_path;
}

std::span<const std::byte> BinaryFile::content() const
{
    return m_content;
}
