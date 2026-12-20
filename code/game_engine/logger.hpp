#pragma once

// Writes the app's log lines, each ended with a line feed: info() to stdout, error() to stderr. Takes a format
// string and its arguments, as std::println does.
//
// A line that can't be written is dropped, with nothing thrown, so a log line never stops the app. std::println
// throws when a write fails, such as when the output is a pipe that the launcher or IDE that started the app has
// since closed.
class Logger
{
public:
    // Only static functions: there is nothing to create.
    Logger() = delete;

    template <typename... Arguments>
    static void info(const std::format_string<Arguments...> format, Arguments&&... arguments) noexcept
    {
        write(stdout, format, std::forward<Arguments>(arguments)...);
    }

    template <typename... Arguments>
    static void error(const std::format_string<Arguments...> format, Arguments&&... arguments) noexcept
    {
        write(stderr, format, std::forward<Arguments>(arguments)...);
    }

private:
    template <typename... Arguments>
    static void write(FILE* const stream, const std::format_string<Arguments...> format, Arguments&&... arguments) noexcept
    {
        // Anything, as running out of memory while formatting is no more a reason to stop than a closed pipe.
        try
        {
            std::println(stream, format, std::forward<Arguments>(arguments)...);
        }
        catch (...)
        {
        }
    }
};
