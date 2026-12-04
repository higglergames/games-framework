#pragma once

#include <filesystem>
#include <string>

// The full text of a file, read when the object is created. Throws if the file cannot be read.
class TextFile
{
public:
    explicit TextFile(const std::filesystem::path& path);

    [[nodiscard]] const std::filesystem::path& path() const;
    [[nodiscard]] const std::string&           content() const;

private:
    std::filesystem::path m_path;
    std::string           m_content;
};
