#include "file_replacer.hpp"

#include "windows_error.hpp"

#include "core/utf8.hpp"

namespace
{
    // The reason for the last Win32 error, such as "Access is denied.", for messages.
    std::string last_error()
    {
        const DWORD error = GetLastError();

        return std::format("{} (error {})", platform::WindowsError::message(error), error);
    }

    // An open Win32 file, closed when it goes.
    class FileHandle
    {
    public:
        explicit FileHandle(const HANDLE handle)
            : m_handle(handle)
        {
        }

        ~FileHandle()
        {
            if (m_handle != INVALID_HANDLE_VALUE)
            {
                CloseHandle(m_handle);
            }
        }

        FileHandle(const FileHandle&)            = delete;
        FileHandle& operator=(const FileHandle&) = delete;

        [[nodiscard]] HANDLE get() const
        {
            return m_handle;
        }

        // Closes it now, so the file can be moved. False if closing failed.
        bool close()
        {
            const HANDLE handle = std::exchange(m_handle, INVALID_HANDLE_VALUE);

            return CloseHandle(handle) != FALSE;
        }

    private:
        HANDLE m_handle { };
    };
}

namespace platform
{
    FileReplacer::FileReplacer(std::filesystem::path path)
        : m_path(std::move(path))
        , m_temporary(m_path)
    {
        m_temporary += ".tmp";
    }

    void FileReplacer::replace(const std::string_view contents) const
    {
        try
        {
            write_temporary(contents);

            // Write-through makes the move itself reach the disk before it returns.
            if (MoveFileExW(m_temporary.c_str(), m_path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) == FALSE)
            {
                throw std::runtime_error(std::format("couldn't put it in place: {}", last_error()));
            }
        }
        catch (...)
        {
            std::error_code ignored;
            std::filesystem::remove(m_temporary, ignored);

            throw;
        }
    }

    const std::filesystem::path& FileReplacer::path() const
    {
        return m_path;
    }

    void FileReplacer::write_temporary(const std::string_view contents) const
    {
        FileHandle file { CreateFileW(m_temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr) };

        if (file.get() == INVALID_HANDLE_VALUE)
        {
            throw std::runtime_error(std::format("couldn't make {}: {}", core::utf8::to_string(m_temporary), last_error()));
        }

        std::string_view left = contents;

        while (!left.empty())
        {
            const auto size    = static_cast<DWORD>(std::min<std::size_t>(left.size(), 1 << 20));
            DWORD      written = 0;

            if (WriteFile(file.get(), left.data(), size, &written, nullptr) == FALSE || written == 0)
            {
                throw std::runtime_error(std::format("couldn't write {}: {}", core::utf8::to_string(m_temporary), last_error()));
            }

            left.remove_prefix(written);
        }

        // Without this the text may still be only in memory when the move reaches the disk, and a power cut
        // would leave an empty file in place of the settings.
        if (FlushFileBuffers(file.get()) == FALSE)
        {
            throw std::runtime_error(std::format("couldn't flush {}: {}", core::utf8::to_string(m_temporary), last_error()));
        }

        if (!file.close())
        {
            throw std::runtime_error(std::format("couldn't close {}: {}", core::utf8::to_string(m_temporary), last_error()));
        }
    }
}
