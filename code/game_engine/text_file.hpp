#pragma once

// The full text of a file, read when the object is created. Throws if the file cannot be read. A UTF-8 byte order
// mark at the start, which some editors on Windows write, is left out.
class TextFile
{
public:
    explicit TextFile(const std::filesystem::path& path);

    // The text without the UTF-8 byte order mark at its start, if it has one.
    [[nodiscard]] static std::string_view without_byte_order_mark(std::string_view text);

    [[nodiscard]] const std::filesystem::path& path() const;
    [[nodiscard]] const std::string&        content() const;

private:
    std::filesystem::path m_path;
    std::string           m_content;
};
