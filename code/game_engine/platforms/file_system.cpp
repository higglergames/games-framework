#include "file_system.hpp"

#include "windows_error.hpp"

#include "core/utf8.hpp"

namespace platform
{
    bool FileSystem::exists(const std::filesystem::path& path)
    {
        std::error_code error;

        const auto found = std::filesystem::exists(path, error);

        if (error)
        {
            throw std::runtime_error(std::format("Couldn't look for '{}': {}", core::utf8::to_string(path), WindowsError::message(error)));
        }

        return found;
    }

    void FileSystem::make_folder_of(const std::filesystem::path& file)
    {
        // create_directories("") fails.
        if (!file.has_parent_path())
        {
            return;
        }

        std::error_code error;

        create_directories(file.parent_path(), error);

        if (error)
        {
            throw std::runtime_error(std::format("Couldn't make the folder '{}': {}", core::utf8::to_string(file.parent_path()), WindowsError::message(error)));
        }
    }

    void FileSystem::copy_file(const std::filesystem::path& from, const std::filesystem::path& to)
    {
        std::error_code error;

        std::filesystem::copy_file(from, to, std::filesystem::copy_options::overwrite_existing, error);

        if (error)
        {
            throw std::runtime_error(std::format("Couldn't copy '{}' to '{}': {}", core::utf8::to_string(from), core::utf8::to_string(to), WindowsError::message(error)));
        }
    }

    bool FileSystem::is_settled(const std::filesystem::path& file)
    {
        // Not sharing it for writing makes this fail while another program writes.
        const HANDLE handle = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

        if (handle == INVALID_HANDLE_VALUE)
        {
            return false;
        }

        CloseHandle(handle);

        return true;
    }
}
