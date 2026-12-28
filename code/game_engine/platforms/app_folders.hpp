#pragma once

namespace platform
{
    // The folder an app runs from, which its data is beside, and the one it writes to.
    class AppFolders
    {
    public:
        // Finds them for the app with the name, in UTF-8, and makes the one it writes to. Throws if a folder can't have
        // the name.
        explicit AppFolders(std::string_view name);

        // The folder of the running executable.
        [[nodiscard]] const std::filesystem::path& app() const;

        // Where the app writes its settings, caches and log: the folder with its name in the user's %LOCALAPPDATA%, as
        // Windows expects. The one beside the executable can't be written under Program Files, and a 64-bit program gets
        // no file virtualisation there. If the user's can't be found or made, it is the app's folder after all.
        [[nodiscard]] const std::filesystem::path& user() const;

        // Why user() isn't the user's own folder, or empty when it is. It isn't logged, as the log goes in that folder.
        [[nodiscard]] const std::string& problem() const;

    private:
        [[nodiscard]] static std::filesystem::path executable_directory();

        std::filesystem::path m_app;
        std::filesystem::path m_user;
        std::string           m_problem;
    };
}
