#pragma once

// The full text of a file, read when the object is created. Throws if the file cannot be read. A UTF-8 byte order
// mark at the start, which some editors on Windows write, is left out.
class TextFile
{
public:
    explicit TextFile(const std::filesystem::path& path);

    [[nodiscard]] const std::filesystem::path& path() const;
    [[nodiscard]] const std::string&        content() const;

private:
    std::filesystem::path m_path;
    std::string           m_content;
};
