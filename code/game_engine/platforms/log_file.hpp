#pragma once

namespace platform
{
    class LogFile
    {
    public:
        // Sends the standard output and error to the file, if nothing is behind them. A build without a console, such as
        // Release opened from Explorer, has neither, and what is written to them is lost, so its warnings, such as a
        // sound that couldn't be loaded, can be read there after a run. Each run starts a new log. If the file can't be
        // written, they go to NUL, and their messages are lost. Call it once, before anything is logged.
        static void replace_missing_console(const std::filesystem::path& path);

        LogFile() = delete;
    };
}
