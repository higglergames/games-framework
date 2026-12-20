#pragma once

#include "utf8.hpp"

// Reads a whole file into memory in one read, sized from the file's length. It is far faster than reading through
// istreambuf_iterator, one character at a time, especially in Debug builds.
class FileReader
{
public:
    // Buffer is a contiguous container of bytes or characters, such as std::vector<std::byte> or std::string. The
    // file is opened in binary mode, so the content is exactly as it is on disk.
    template <typename Buffer>
    [[nodiscard]] static Buffer read(const std::filesystem::path& path)
    {
        static_assert(sizeof(typename Buffer::value_type) == 1, "a file is read into a buffer of single bytes");

        std::ifstream file { path, std::ios::binary | std::ios::ate };

        if (!file)
        {
            throw std::runtime_error(std::format("Failed to open file '{}'", Utf8::from_path(path)));
        }

        // Opened at the end, so the position is the file's length.
        const std::streamoff size = file.tellg();

        if (size < 0 || !file.seekg(0))
        {
            throw std::runtime_error(std::format("Failed to read file '{}'", Utf8::from_path(path)));
        }

        Buffer content;
        content.resize(static_cast<std::size_t>(size));

        if (!file.read(reinterpret_cast<char*>(content.data()), size))
        {
            throw std::runtime_error(std::format("Failed to read file '{}'", Utf8::from_path(path)));
        }

        return content;
    }

    FileReader() = delete;
};
