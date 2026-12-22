#include "game/game.hpp"

#include "logger.hpp"
#include "platforms/windows_error.hpp"

// INFO on laptops with two GPUs, NVIDIA Optimus and AMD switchable graphics start an app on the power-saving
// integrated one unless its exe exports these, which their drivers look up by name when it starts. Their names
// and types are the drivers', so they keep them, and C linkage, which keeps the names as they are in the exe.
extern "C"
{
    __declspec(dllexport) DWORD NvOptimusEnablement                  = 1;
    __declspec(dllexport) int   AmdPowerXpressRequestHighPerformance = 1;
}

namespace
{
    // The folder of the running executable. The build copies the shaders next to it.
    std::filesystem::path executable_directory()
    {
        std::wstring path(MAX_PATH, L'\0');

        while (true)
        {
            const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));

            if (length < path.size())
            {
                path.resize(length);
                return std::filesystem::path { path }.parent_path();
            }

            path.resize(path.size() * 2);
        }
    }

    // Where the game writes its files.
    struct user_folder
    {
        std::filesystem::path path;

        // Why it isn't the user's own folder, or empty when it is.
        std::string problem;
    };

    // Where the game writes its settings, caches and log: its own folder in the user's %LOCALAPPDATA%, made if it
    // isn't there, as Windows expects. The folder beside the executable can't be written under Program Files,
    // and a 64-bit program gets no file virtualisation there. If the user's folder can't be found or made, it
    // is the app's folder after all, and says why. It logs nothing itself, as the log is in the folder it finds.
    user_folder find_user_folder(const std::filesystem::path& app_directory)
    {
        PWSTR local_app_data = nullptr;

        const HRESULT found = SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &local_app_data);

        std::filesystem::path directory;

        if (SUCCEEDED(found))
        {
            directory = std::filesystem::path { local_app_data } / L"Games Framework";
        }

        // Freed even when it failed, as the function asks.
        CoTaskMemFree(local_app_data);

        std::error_code error;

        if (!directory.empty() && (std::filesystem::create_directories(directory, error), !error))
        {
            return { .path = directory, .problem = { } };
        }

        return { .path = app_directory, .problem = SUCCEEDED(found) ? platform::WindowsError::message(error) : std::format("error {:#010x}", static_cast<std::uint32_t>(found)) };
    }

    // A build without a console, such as Release opened from Explorer, has no standard output or error, and
    // what is written to them is lost. Those go to log.txt in the user's folder instead, so its warnings, such as
    // a sound that couldn't be loaded or settings that couldn't be saved, can still be read after a run. Each run
    // starts a new log. If it can't be written, they go to NUL, and their messages are lost.
    void log_output_without_console(const std::filesystem::path& user_directory)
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
        const bool logging  = _wfreopen_s(&reopened, (user_directory / "log.txt").c_str(), L"w", streams.front()) == 0;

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

    // Shows an error that stops the game in a message box, since the builds without a console would otherwise
    // close without a word. The message is UTF-8, as file paths in it can be.
    void show_fatal_error(const std::string_view message)
    {
        const int length = MultiByteToWideChar(CP_UTF8, 0, message.data(), static_cast<int>(message.size()), nullptr, 0);

        std::wstring text(static_cast<std::size_t>(length), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, message.data(), static_cast<int>(message.size()), text.data(), length);

        MessageBoxW(nullptr, text.c_str(), L"Games Framework", MB_OK | MB_ICONERROR);
    }
}

int main(const int argc, char* argv[])
{
    // The folder the app runs from, which the build copies its data next to, and the one it writes to.
    const std::filesystem::path app_directory = executable_directory();
    const user_folder           user          = find_user_folder(app_directory);

    log_output_without_console(user.path);

    // Only now that the log is open.
    if (!user.problem.empty())
    {
        Logger::error("Couldn't make the game's folder in %LOCALAPPDATA% ({}), so it writes beside the app", user.problem);
    }

    try
    {
        // --showcase flies the camera along cinematics/showcase.txt, with only the scene on the screen, as a demo
        // reel of the framework.
        const std::vector<std::string_view> arguments(argv + 1, argv + argc);

        Game game { app_directory, user.path, std::ranges::contains(arguments, std::string_view { "--showcase" }) };

        game.run();
    }
    catch (const std::exception& exception)
    {
        // The box first, so the player is told even if the log line can't be written.
        show_fatal_error(exception.what());
        Logger::error("{}", exception.what());

        return 1;
    }

    return 0;
}
