#include "text_file.hpp"

#include "file_reader.hpp"

TextFile::TextFile(const std::filesystem::path& path)
    : m_path(path)
    , m_content(FileReader::read<std::string>(path))
{
}

const std::filesystem::path& TextFile::path() const
{
    return m_path;
}

const std::string& TextFile::content() const
{
    return m_content;
}
