#include "windows_error.hpp"

namespace platform
{
    std::string WindowsError::message(const DWORD error)
    {
        // Windows makes a buffer as long as the text, which is freed at the end. With that flag, the parameter for
        // the buffer takes the address of a pointer to it. The text comes without its inserts, since nothing is
        // given to put in place of a %1.
        wchar_t* buffer = nullptr;

        constexpr DWORD FLAGS = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;

        const DWORD length = FormatMessageW(FLAGS, nullptr, error, 0, reinterpret_cast<wchar_t*>(&buffer), 0, nullptr);

        const std::unique_ptr<wchar_t, decltype(&LocalFree)> owner { buffer, &LocalFree };

        std::wstring_view text { buffer, length };

        // The texts end in a line break.
        text = text.substr(0, text.find_last_not_of(L"\r\n ") + 1);

        if (text.empty())
        {
            return "unknown error";
        }

        const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);

        std::string message(static_cast<std::size_t>(size), '\0');
        WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), message.data(), size, nullptr, nullptr);

        return message;
    }

    std::string WindowsError::message(const std::error_code& error)
    {
        return std::format("{} (error {})", message(static_cast<DWORD>(error.value())), error.value());
    }
}
