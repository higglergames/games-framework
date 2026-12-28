#include "log_file.hpp"

namespace platform
{
    void LogFile::replace_missing_console(const std::filesystem::path& path)
    {
        // INFO _fileno is -2 for a stream with nothing behind it.
        std::vector<FILE*> streams;

        for (FILE* stream : { stdout, stderr })
        {
            if (_fileno(stream) < 0)
            {
                streams.push_back(stream);
            }
        }

        if (streams.empty())
        {
            return;
        }

        FILE*      reopened = nullptr;
        const bool logging  = _wfreopen_s(&reopened, path.c_str(), L"w", streams.front()) == 0;

        for (FILE* stream : streams)
        {
            if (!logging)
            {
                freopen_s(&reopened, "NUL", "w", stream);
            }
            else if (stream != streams.front())
            {
                // INFO the C runtime won't open a file twice for writing, so the other stream gets a descriptor of
                // its own from NUL, which is then made to write to the log's, sharing its place in the file.
                freopen_s(&reopened, "NUL", "w", stream);
                _dup2(_fileno(streams.front()), _fileno(stream));
            }

            // Written as it happens, so the log holds everything up to a crash, in the order it happened.
            setvbuf(stream, nullptr, _IONBF, 0);
        }
    }
}
