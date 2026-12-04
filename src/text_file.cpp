#include "text_file.hpp"

#include <format>
#include <fstream>
#include <iterator>
#include <stdexcept>

TextFile::TextFile(const std::filesystem::path& path)
    : m_path(path)
{
    // Binary mode keeps the content exactly as it is on disk.
    std::ifstream file { path, std::ios::binary };

    if (!file)
    {
        throw std::runtime_error(std::format("Failed to open file '{}'", path.string()));
    }

    m_content.assign(std::istreambuf_iterator<char> { file }, std::istreambuf_iterator<char> { });

    if (file.bad())
    {
        throw std::runtime_error(std::format("Failed to read file '{}'", path.string()));
    }
}

const std::filesystem::path& TextFile::path() const
{
    return m_path;
}

const std::string& TextFile::content() const
{
    return m_content;
}
