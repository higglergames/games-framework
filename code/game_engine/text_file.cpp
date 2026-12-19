#include "text_file.hpp"

#include "file_reader.hpp"

// What a UTF-8 byte order mark, U+FEFF, is in UTF-8.
constexpr std::string_view BYTE_ORDER_MARK = "\xEF\xBB\xBF";

TextFile::TextFile(const std::filesystem::path& path)
    : m_path(path)
    , m_content(FileReader::read<std::string>(path))
{
    if (m_content.starts_with(BYTE_ORDER_MARK))
    {
        m_content.erase(0, BYTE_ORDER_MARK.size());
    }
}

std::string_view TextFile::without_byte_order_mark(const std::string_view text)
{
    return text.starts_with(BYTE_ORDER_MARK) ? text.substr(BYTE_ORDER_MARK.size()) : text;
}

const std::filesystem::path& TextFile::path() const
{
    return m_path;
}

const std::string& TextFile::content() const
{
    return m_content;
}
