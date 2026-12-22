#pragma once

namespace platform
{
    // What Windows says about its error codes, for messages and logs.
    class WindowsError
    {
    public:
        // Only static functions: there is nothing to create.
        WindowsError() = delete;

        // The text for a Win32 error code, such as "Access is denied." for 5, in the language of the user's Windows
        // and in UTF-8, or "unknown error" if it has none. std::system_category().message() gives it in the PC's own
        // code page instead, which breaks the characters outside ASCII that most languages have.
        [[nodiscard]] static std::string message(DWORD error);

        // The same for an error std::filesystem gave, with its number, such as "Access is denied. (error 5)".
        [[nodiscard]] static std::string message(const std::error_code& error);
    };
}
