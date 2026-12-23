#pragma once

// Reads a file again each time it is saved, so changes to it show while the game runs. It is for making the game: watch
// the file in the repository rather than the copy next to the executable, and only in Debug builds.
//
//     FileWatcher watcher { path, [&layout](const std::filesystem::path& path) { layout.reload(InterfaceFile { TextFile { path } }); } };
class FileWatcher
{
public:
    // reload reads the file, and throws, leaving things as they were, if it has a mistake. The game has already read
    // the file as it is now, so it isn't called until the next save. Throws if there is no file.
    FileWatcher(std::filesystem::path path, std::function<void(const std::filesystem::path&)> reload);

    // Calls reload if the file was saved since the last time and nothing is still writing it, looking a few times a
    // second. Call it every frame, before what uses the file. A mistake is logged, and the file is tried again when it
    // is next saved.
    void update();

private:
    // When the file was last saved, or nothing while it isn't there, such as while an editor replaces it.
    [[nodiscard]] std::optional<std::filesystem::file_time_type> saved() const;

    std::filesystem::path                             m_path;
    std::function<void(const std::filesystem::path&)> m_reload;
    std::filesystem::file_time_type                   m_saved;
    std::chrono::steady_clock::time_point             m_looked;
};
