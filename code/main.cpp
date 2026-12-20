#include "game/game.hpp"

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

    // A build without a console, opened from Explorer, has no standard output or error, and std::println to them
    // then throws. Those go to NUL instead, so their messages are simply lost.
    void discard_output_without_console()
    {
        for (FILE* stream : { stdout, stderr })
        {
            // INFO _fileno is -2 for a stream with nothing behind it.
            if (_fileno(stream) < 0)
            {
                FILE* reopened = nullptr;
                freopen_s(&reopened, "NUL", "w", stream);
            }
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
    discard_output_without_console();

    try
    {
        // --showcase flies the camera along cinematics/showcase.txt, with only the scene on the screen, as a demo
        // reel of the framework.
        const std::vector<std::string_view> arguments(argv + 1, argv + argc);

        // The folder the app runs from, which the build copies its data next to.
        Game game { executable_directory(), std::ranges::contains(arguments, std::string_view { "--showcase" }) };

        game.run();
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "{}", exception.what());
        show_fatal_error(exception.what());

        return 1;
    }

    return 0;
}
